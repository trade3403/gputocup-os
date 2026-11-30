import json,subprocess,re
cases=json.load(open('cases.json'))
correct=0
for path,pred,label in cases:
    s=subprocess.check_output(['./infer','trained.bin',path],text=True)
    print(s.strip())
    actual=int(re.search(r'class=(\d+)',s)[1])
    assert actual==pred
    correct+=actual==label
assert correct>=27
print('real_digits_correct=',correct,'/',len(cases))
