# Training/export is a CI-only tool; deployed inference is C++.
import numpy as np
from sklearn.datasets import load_digits
from sklearn.model_selection import train_test_split
from sklearn.neural_network import MLPClassifier
from pathlib import Path
import json
x,y=load_digits(return_X_y=True)
# Center 8x8 real handwritten digits in the 28x28 input.
z=np.zeros((len(x),28,28),dtype=np.float32)
z[:,10:18,10:18]=x.reshape(-1,8,8)/16
a,b,c,d=train_test_split(z.reshape(-1,784),y,test_size=.2,random_state=42,stratify=y)
m=MLPClassifier(hidden_layer_sizes=(128,),random_state=42,max_iter=150)
m.fit(a,c)
assert m.score(b,d)>.90
np.concatenate([m.coefs_[0].ravel(),m.intercepts_[0],m.coefs_[1].ravel(),m.intercepts_[1]]).astype('<f4').tofile('trained.bin')
out=[]
for i in range(30):
    path=f'digit-{i}.bin'
    b[i].astype('<f4').tofile(path)
    out.append([path,int(m.predict(b[i:i+1])[0]),int(d[i])])
Path('cases.json').write_text(json.dumps(out))
print('heldout_accuracy=',m.score(b,d))
