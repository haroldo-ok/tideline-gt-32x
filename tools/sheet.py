import sys
from PIL import Image
f=sys.argv[2:];I=[Image.open(x).convert('RGB') for x in f];n=3
W=Image.new('RGB',(n*256,(len(I)+n-1)//n*192))
for i,m in enumerate(I):W.paste(m,(i%n*256,i//n*192))
W.resize((W.width*2,W.height*2),0).save(sys.argv[1])
