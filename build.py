import subprocess
import os
import argparse

def execute():
    ctestCommand = 'ctest'
    
    if (config.get('tests') != ""):
        ctestCommand += ' -R ' + config.get('tests')
    if (config.get('verbose')):
        ctestCommand += ' --verbose'

    p3 = subprocess.Popen([ctestCommand], stdout=subprocess.PIPE, universal_newlines=True, shell=True)
    for stdout_line in iter(p3.stdout.readline, ""):
        yield stdout_line
    p3.stdout.close()
    p3.wait()

parser = argparse.ArgumentParser(description="Just an example",
                                 formatter_class=argparse.ArgumentDefaultsHelpFormatter)
parser.add_argument("-v", "--verbose", action="store_true", help="increase verbosity")
parser.add_argument('-t', "--tests", default="", help='Specify a test name')
args = parser.parse_args()
config = vars(args)

p1 = subprocess.Popen('cmake . -B Build', shell=True, stdout=subprocess.PIPE)
p1.wait()
p2 = subprocess.Popen('cmake --build build', shell=True, stdout=subprocess.PIPE)
p2.wait()

if (p2.returncode == 0):
    print("Build successful, running tests")
    os.chdir('build')

    for line in execute():
        print(line, end="")