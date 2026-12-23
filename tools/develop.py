import sys,numpy as np,cv2
n,w,h,ex,q=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),int(sys.argv[5])
a=np.fromfile(n+'.raw','<f4').reshape(h,w,3)*ex
a=a*(2.51*a+.03)/(a*(2.43*a+.59)+.14) if n!='wood' else a
u=(np.clip(a,0,1)**(1/2.2)*255+.5).astype('uint8')[:,:,::-1]
if n!='wood':u=cv2.fastNlMeansDenoisingColored(u,None,3,3,3,11)
if n=='pk':
    al=np.fromfile('pk.a','uint8').reshape(h,w,1);cv2.imwrite('pk.png',np.concatenate([u,al],2))
else: cv2.imwrite(n+'.jpg',u,[cv2.IMWRITE_JPEG_QUALITY,q])
