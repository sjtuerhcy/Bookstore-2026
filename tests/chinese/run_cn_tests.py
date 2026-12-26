import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BINARY = os.path.join(ROOT, 'code')

if not os.path.exists(BINARY):
    print('缺少 ./code，先编译：g++ -std=c++17 -O2 -Iinclude frontend/main.cpp src/*.cpp -o code')
    sys.exit(1)

cases = sorted(name[:-3] for name in os.listdir(HERE) if name.endswith('.in'))
passed = 0
for case in cases:
    with open(os.path.join(HERE, case + '.in'), encoding='utf-8') as f:
        text = f.read()
    with open(os.path.join(HERE, case + '.out'), encoding='utf-8') as f:
        expected = f.read()
    with tempfile.TemporaryDirectory() as work:
        result = subprocess.run([BINARY], input=text, capture_output=True,
                                text=True, encoding='utf-8', cwd=work)
    if result.stdout == expected:
        passed += 1
        print(case, 'PASS')
        continue
    print(case, 'FAIL')
    actual = result.stdout.split('\n')
    want = expected.split('\n')
    for i in range(max(len(actual), len(want))):
        a = actual[i] if i < len(actual) else '<缺失>'
        b = want[i] if i < len(want) else '<多余>'
        if a != b:
            print('  第', i + 1, '行')
            print('  期望', repr(b))
            print('  实际', repr(a))
            break
    if result.stderr:
        print('  stderr:', result.stderr[:200])

print('通过', passed, '/', len(cases))
sys.exit(0 if passed == len(cases) else 1)
