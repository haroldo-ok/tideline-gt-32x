/*
 * harness.c - headless libretro host to drive a Sega 32X ROM inside PicoDrive.
 *
 * Boots the ROM, runs a scripted controller sequence, and dumps frames as PPM
 * so run_tests.py can assert on them (black-screen guard, transitions, crops).
 *
 * Build (see tests/Makefile):
 *   cc -O2 -std=c11 -o harness harness.c -ldl
 *
 * Run:
 *   ./harness <core.so> <rom.32x> <script.txt> <outdir>
 *
 * Script language (one command per line, '#' = comment):
 *   run <n>            run n frames
 *   press <btn> <n>    hold btn for n frames, then release
 *   hold <btn>         press and keep held
 *   release <btn>      release a held button
 *   port <0|1>         choose which pad subsequent commands drive
 *   shot <name>        write <outdir>/<name>.ppm from the latest frame
 * Buttons: up down left right a b c start x y z mode
 *
 * This is a minimal, self-contained libretro frontend: it declares only the
 * subset of the libretro ABI it needs, so no libretro.h is required.
 * NOTE: the Genesis/32X button->libretro-id mapping is core-dependent; adjust
 * the BTN table below if a press does not register with your PicoDrive build.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- minimal libretro ABI ------------------------------------------------ */
struct retro_game_info { const char *path; const void *data; size_t size; const char *meta; };
struct retro_game_geometry { unsigned base_width, base_height, max_width, max_height; float aspect_ratio; };
struct retro_system_timing { double fps; double sample_rate; };
struct retro_system_av_info { struct retro_game_geometry geometry; struct retro_system_timing timing; };

typedef bool (*env_t)(unsigned cmd, void *data);
typedef void (*video_t)(const void *data, unsigned w, unsigned h, size_t pitch);
typedef void (*audio_t)(int16_t l, int16_t r);
typedef size_t (*audio_batch_t)(const int16_t *data, size_t frames);
typedef void (*poll_t)(void);
typedef int16_t (*input_t)(unsigned port, unsigned device, unsigned index, unsigned id);

#define ENV_GET_CAN_DUPE            3
#define ENV_GET_SYSTEM_DIRECTORY    9
#define ENV_SET_PIXEL_FORMAT        10
#define ENV_GET_VARIABLE            15
#define ENV_GET_VARIABLE_UPDATE     17
#define ENV_SET_SUPPORT_NO_GAME     18
#define ENV_GET_SAVE_DIRECTORY      31
#define ENV_GET_INPUT_BITMASKS      51
#define ENV_GET_CORE_OPTIONS_VERSION 52

#define DEVICE_JOYPAD 1
/* libretro joypad ids */
#define ID_B 0
#define ID_Y 1
#define ID_START 3
#define ID_UP 4
#define ID_DOWN 5
#define ID_LEFT 6
#define ID_RIGHT 7
#define ID_A 8
#define ID_X 9
#define ID_L 10
#define ID_R 11

/* name -> libretro id. Genesis mapping is core-dependent; tweak if needed. */
static const struct { const char *name; unsigned id; } BTN[] = {
    {"up", ID_UP}, {"down", ID_DOWN}, {"left", ID_LEFT}, {"right", ID_RIGHT},
    {"a", ID_Y}, {"b", ID_B}, {"c", ID_A}, {"start", ID_START},
    {"x", ID_X}, {"y", ID_L}, {"z", ID_R}, {"mode", 2 /*SELECT*/},
};

/* ---- core symbols -------------------------------------------------------- */
static void  (*retro_init)(void);
static void  (*retro_deinit)(void);
static void  (*retro_set_environment)(env_t);
static void  (*retro_set_video_refresh)(video_t);
static void  (*retro_set_audio_sample)(audio_t);
static void  (*retro_set_audio_sample_batch)(audio_batch_t);
static void  (*retro_set_input_poll)(poll_t);
static void  (*retro_set_input_state)(input_t);
static bool  (*retro_load_game)(const struct retro_game_info *);
static void  (*retro_run)(void);
static void  (*retro_unload_game)(void);
static void  (*retro_get_system_av_info)(struct retro_system_av_info *);

/* ---- state --------------------------------------------------------------- */
static int      pixfmt = 0;            /* 0=0RGB1555, 1=XRGB8888, 2=RGB565 */
static uint32_t pad[2];                /* held button bitmask per port     */
static char     sysdir[] = ".";

#define MAXW 512
#define MAXH 512
static uint8_t  rgb[MAXW * MAXH * 3];
static unsigned fw, fh;
static int      have_frame;

static bool cb_env(unsigned cmd, void *data)
{
    switch (cmd & 0xFFFF) {
    case ENV_SET_PIXEL_FORMAT:
        pixfmt = *(const int *)data;
        return pixfmt >= 0 && pixfmt <= 2;
    case ENV_GET_CAN_DUPE:
        *(bool *)data = true; return true;
    case ENV_GET_SYSTEM_DIRECTORY:
    case ENV_GET_SAVE_DIRECTORY:
        *(const char **)data = sysdir; return true;
    case ENV_GET_VARIABLE:
        {const char**v=data;if(getenv("REGION")&&!strcmp(v[0],"picodrive_region")){v[1]=getenv("REGION");return true;}if(getenv("NODRC")&&!strcmp(v[0],"picodrive_drc")){v[1]="disabled";return true;}}
        return false;
    case ENV_GET_VARIABLE_UPDATE:
        *(bool *)data = false; return true;
    case ENV_GET_INPUT_BITMASKS:
        return false;
    case ENV_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)data = 0; return true;
    case ENV_SET_SUPPORT_NO_GAME:
        return true;
    default:
        /* accept SET_* notifications, reject unknown GETs */
        return false;
    }
}

static void store_frame(const void *src, unsigned w, unsigned h, size_t pitch)
{
    if (!src || w > MAXW || h > MAXH) return;
    const uint8_t *base = src;
    for (unsigned y = 0; y < h; y++) {
        for (unsigned x = 0; x < w; x++) {
            unsigned r, g, b;
            if (pixfmt == 1) {                     /* XRGB8888 */
                uint32_t v = ((const uint32_t *)(base + y * pitch))[x];
                r = (v >> 16) & 255; g = (v >> 8) & 255; b = v & 255;
            } else {
                uint16_t v = ((const uint16_t *)(base + y * pitch))[x];
                if (pixfmt == 2) {                 /* RGB565 */
                    r = ((v >> 11) & 31) * 255 / 31;
                    g = ((v >> 5) & 63) * 255 / 63;
                    b = (v & 31) * 255 / 31;
                } else {                           /* 0RGB1555 */
                    r = ((v >> 10) & 31) * 255 / 31;
                    g = ((v >> 5) & 31) * 255 / 31;
                    b = (v & 31) * 255 / 31;
                }
            }
            uint8_t *p = &rgb[(y * w + x) * 3];
            p[0] = r; p[1] = g; p[2] = b;
        }
    }
    fw = w; fh = h; have_frame = 1;
}

static void cb_video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (data && data != (const void *)-1) store_frame(data, w, h, pitch);
}
static void cb_audio(int16_t l, int16_t r) { (void)l; (void)r; }
static FILE*wav;
static size_t cb_audio_batch(const int16_t *d, size_t f) { if(wav)fwrite(d,4,f,wav); return f; }
static void cb_poll(void) {}
static int16_t cb_input(unsigned port, unsigned dev, unsigned idx, unsigned id)
{
    if (port > 1 || dev != DEVICE_JOYPAD || idx != 0) return 0;
    return (pad[port] >> id) & 1;
}

static void *load_sym(void *h, const char *n)
{
    void *p = dlsym(h, n);
    if (!p) { fprintf(stderr, "missing symbol %s\n", n); exit(2); }
    return p;
}

static void write_ppm(const char *dir, const char *name)
{
    if (!have_frame) { fprintf(stderr, "shot %s: no frame yet\n", name); exit(3); }
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(3); }
    fprintf(f, "P6\n%u %u\n255\n", fw, fh);
    fwrite(rgb, 1, (size_t)fw * fh * 3, f);
    fclose(f);
}

static unsigned btn_id(const char *name)
{
    for (size_t i = 0; i < sizeof BTN / sizeof BTN[0]; i++)
        if (!strcmp(name, BTN[i].name)) return BTN[i].id;
    fprintf(stderr, "unknown button: %s\n", name); exit(4);
}

static uint16_t*regs;static void*(*get_mem)(unsigned);static void(*do_reset)(void);static int tv[16];static double dsum;static long total;static FILE*wav;static int lo=999,cnt,sum,sec,sn,ls=-1;
static FILE*vid;static void step(void){retro_run();total++;if(vid)fwrite(rgb,1,fw*fh*3,vid);{int t=regs[0x2E/2];if(t==0xDEAD){printf("SH-2 CRASH at frame %ld\n",total);exit(9);}tv[(t>>12)&15]=t&0xFFF;
  if((t>>12)==5){int s=t&0xFFF;if(ls>=0){sec+=(s-ls)&0xFFF;}ls=s;}cnt++;dsum+=tv[6]>>8;if(++sn==60){sum+=sec;if(getenv("LOWFPS")&&sec<24)printf("[f%ld state %d leg %d stage %d clip %d: %.0f fps detail %d polys %d]\n",total,tv[0]>>4,tv[0]&15,tv[1]>>4,tv[1]&15,(double)sec,tv[6]>>8,(tv[7]&0x7ff)*2);if(sec<lo)lo=sec;sec=sn=0;}}}
static int var(const char*n){if(!strcmp(n,"state"))return tv[0]>>4;if(!strcmp(n,"leg"))return tv[0]&15;if(!strcmp(n,"stage"))return tv[1]>>4;if(!strcmp(n,"clip"))return tv[1]&15;if(!strcmp(n,"speed"))return tv[2];if(!strcmp(n,"carx"))return ((tv[3]^0x800)-0x800)*4;
  if(!strcmp(n,"timer"))return tv[4]>>1;if(!strcmp(n,"finished"))return tv[4]&1;if(!strcmp(n,"seq"))return tv[5];if(!strcmp(n,"detail"))return tv[6]>>8;if(!strcmp(n,"blocks"))return tv[6]&255;if(!strcmp(n,"polys"))return (tv[7]&0x7FF)*2;if(!strcmp(n,"mode"))return tv[8]>>10;if(!strcmp(n,"level"))return tv[8]>>8&3;if(!strcmp(n,"course"))return tv[8]>>4&15;if(!strcmp(n,"car"))return tv[8]&15;if(!strcmp(n,"gm"))return tv[9]>>10;if(!strcmp(n,"gl"))return tv[9]>>8&3;if(!strcmp(n,"cars"))return tv[9]>>4&15;if(!strcmp(n,"chain"))return tv[9]&15;if(!strcmp(n,"best"))return tv[10];fprintf(stderr,"var %s\n",n);exit(2);}
int main(int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "usage: %s core.so rom.32x script outdir\n", argv[0]);
        return 2;
    }
    const char *core_path = argv[1], *rom_path = argv[2];
    const char *script = argv[3], *outdir = argv[4];

    void *h = dlopen(core_path, RTLD_NOW);
    if (!h) { fprintf(stderr, "dlopen: %s\n", dlerror()); return 2; }

    retro_init          = load_sym(h, "retro_init");
    retro_deinit        = load_sym(h, "retro_deinit");
    retro_set_environment = load_sym(h, "retro_set_environment");
    retro_set_video_refresh = load_sym(h, "retro_set_video_refresh");
    retro_set_audio_sample = load_sym(h, "retro_set_audio_sample");
    retro_set_audio_sample_batch = load_sym(h, "retro_set_audio_sample_batch");
    retro_set_input_poll = load_sym(h, "retro_set_input_poll");
    retro_set_input_state = load_sym(h, "retro_set_input_state");
    retro_load_game     = load_sym(h, "retro_load_game");
    retro_run           = load_sym(h, "retro_run");
    retro_unload_game   = load_sym(h, "retro_unload_game");
    retro_get_system_av_info = load_sym(h, "retro_get_system_av_info");

    retro_set_environment(cb_env);
    retro_set_video_refresh(cb_video);
    retro_set_audio_sample(cb_audio);
    retro_set_audio_sample_batch(cb_audio_batch);
    retro_set_input_poll(cb_poll);
    retro_set_input_state(cb_input);
    retro_init();

    FILE *rf = fopen(rom_path, "rb");
    if (!rf) { perror(rom_path); return 2; }
    fseek(rf, 0, SEEK_END); long sz = ftell(rf); fseek(rf, 0, SEEK_SET);
    void *rom = malloc(sz);
    if (fread(rom, 1, sz, rf) != (size_t)sz) { perror("read rom"); return 2; }
    fclose(rf);

    struct retro_game_info gi = { rom_path, rom, (size_t)sz, NULL };
    if (!retro_load_game(&gi)) { fprintf(stderr, "core rejected ROM\n"); return 2; }
    struct retro_system_av_info av; retro_get_system_av_info(&av);

    regs=dlsym(h,"Pico32x");get_mem=dlsym(h,"retro_get_memory_data");do_reset=dlsym(h,"retro_reset");
    FILE*sf=fopen(script,"r");char line[256],a[64],o[8];int n,b,fail=0,ln=0,fork_;
    while(fgets(line,sizeof line,sf)){ln++;
      if(sscanf(line,"run %d",&n)==1)while(n--)step();
      else if(sscanf(line,"hold %63s",a)==1){pad[0]=0;char*t=strtok(a,"+");for(;t;t=strtok(0,"+"))if(strcmp(t,"none"))pad[0]|=1u<<btn_id(t);}
      else if(sscanf(line,"tap %63s",a)==1){uint32_t q=pad[0];pad[0]|=1u<<btn_id(a);for(n=0;n<10;n++)step();pad[0]=q;for(n=0;n<10;n++)step();}
      else if(sscanf(line,"shot %63s",a)==1)write_ppm(outdir,a);
      else if(sscanf(line,"wav %63s",a)==1){char p[300];snprintf(p,300,"%s/%s.raw",outdir,a);wav=fopen(p,"wb");}
      else if(!strncmp(line,"wavend",6)){fclose(wav);wav=0;}
      else if(!strncmp(line,"recend",6)){pclose(vid);vid=0;fclose(wav);wav=0;}
      else if(!strncmp(line,"rec",3)){char p[900];snprintf(p,900,"%s -v error -y -f rawvideo -pix_fmt rgb24 -s %ux%u -r 59.92 -i - -c:v libx264 -preset ultrafast -qp 0 %s/v.mkv",getenv("FF"),fw,fh,outdir);vid=popen(p,"w");snprintf(p,300,"%s/v.raw",outdir);wav=fopen(p,"wb");}
      else if(!strncmp(line,"reset",5)){do_reset();}
      else if(sscanf(line,"until %63s %7s %d %d",a,o,&b,&n)==4){int c=0;while(n>0){int x=var(a);if(o[0]=='='?x==b:o[0]=='>'?x>b:x<b){if(++c>8)break;}else c=0;step();n--;}if(n<=0){printf("FAIL %d (%s=%d): %s",ln,a,var(a),line);fail++;char q[40];snprintf(q,40,"fail%d",ln);write_ppm(outdir,q);}}
      else if(sscanf(line,"expect %63s %7s %d",a,o,&b)==3){int x=var(a);if(!(o[0]=='='?x==b:o[0]=='>'?x>b:x<b)){printf("FAIL %d (%d): %s",ln,x,line);fail++;}}
      else if(sscanf(line,"print %63s",a)==1)printf("%s=%d ",a,var(a));
      else if(sscanf(line,"fps %d",&n)==1){int s0=var("seq"),b0=var("blocks"),k;for(k=0;k<n;k++)step();for(k=0;k<16&&0;k++)step();printf("fps %.1f (detail %d, sound blocks/s %.1f) ",((var("seq")-s0)&0xFFF)*59.92/n,var("detail"),((var("blocks")-b0)&255)*59.92/n);}
      else if(sscanf(line,"drive %d until %63s %7s %d %d",&fork_,a,o,&b,&n)==5){ /* drive with the pad only: keep the car near x=fork_ */
        while(n-->0){int x=var(a);if(o[0]=='='?x==b:o[0]=='>'?x>b:x<b)break;{static int alt,cool;int lane=fork_;if(cool)cool--;else if(tv[7]&0x800){alt++;cool=50;}if(alt%3==1)lane=fork_>0?420:fork_<0?-420:1330;if(alt%3==2)lane=fork_?fork_/2:-1330;int e=lane-var("carx");pad[0]=(1u<<ID_B)|(e>250?1u<<ID_RIGHT:e<-250?1u<<ID_LEFT:0);}step();}pad[0]=0;if(n<=0){printf("FAIL %d (%s=%d): %s",ln,a,var(a),line);fail++;write_ppm(outdir,"faildrive");}}
      else if(!strncmp(line,"cost",4)){lo=999;dsum=sum=cnt=0;}
      else if(!strncmp(line,"report",6)){printf("frames shown per second: avg %.1f worst-second %.1f  detail setting avg %.2f of 0-3\n",sum*59.92/cnt,lo*59.92/60,dsum/cnt);}
      else if(!strncmp(line,"prof0",5)){unsigned*q=dlsym(h,"prof_hist");if(q)memset(q,0,2*0x40000*4);q=dlsym(h,"prof_rom");if(q)memset(q,0,2*0x200000*4);}
      else if(!strncmp(line,"prof1",5)){unsigned*q=dlsym(h,"prof_hist"),*r=dlsym(h,"prof_rom");if(q){FILE*g=fopen("obj/prof.bin","wb");fwrite(q,4,2*0x40000,g);fwrite(r,4,2*0x200000,g);fclose(g);}}
      else if(!strncmp(line,"sram",4)){uint8_t*m=get_mem(0);int k;for(k=0;k<16;k++)printf("%02x ",m[k]);puts("");}
    }
    printf("%s %s (%ld emulated frames)\n",fail?"FAIL":"ok",script,total);fclose(sf);retro_unload_game();return fail;}
