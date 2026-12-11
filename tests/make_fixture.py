"""Generate deterministic non-musical test signals only. Never deploy these sounds."""
import io,sys,zipfile
import numpy as np
from scipy.io import wavfile
from pathlib import Path
dur=[182.72,30.91,25.86,33.22,12.16,96.02,87.07,21.22,69.03,10.90,18.62,4.97,11.69,23.24,25.25,27.44,21.29,65.54,33.54,64.84,27.55,28.69,17.86,21.77,31.60,4.22,15.86,24.87,30.50,20.93,7.09,7.09,3.34,20.62,14.58,15.98,1.16,3.88,25.29]
out=Path(sys.argv[1])
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
 for i,d in enumerate(dur,1):
  t=np.arange(round(d*16000))/16000
  x=np.rint(10000*np.sin(2*np.pi*(180+9*i)*t)+3000*np.sin(2*np.pi*(1200+11*i)*t)).astype(np.int16)
  b=io.BytesIO();wavfile.write(b,16000,x);z.writestr(f'n{i:02}.wav',b.getvalue())
