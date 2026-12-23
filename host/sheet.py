import sys;from PIL import Image
o,n,*f=sys.argv[1:];n=int(n);im=[Image.open(x) for x in f];S=Image.new('RGB',(n*322,(len(f)+n-1)//n*226))
for i,x in enumerate(im):S.paste(x,(i%n*322,i//n*226))
S.save(o)
