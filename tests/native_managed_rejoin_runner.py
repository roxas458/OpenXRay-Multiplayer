"""Compile the exact native title retry owner with explicit local-world doubles."""
import argparse,pathlib,subprocess,tempfile,shlex,os
root=pathlib.Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler',default=os.environ.get('CXX','c++'))
parser.add_argument('--flags',default='-std=c++17 -Wall -Wextra -Wpedantic -Werror')
args=parser.parse_args()
text=(root/'adapters/openxray16/static_surface_native.inc').read_text()
start=text.index('class RejoinRunner final{')
end=text.index('RejoinRunner& auto_rejoin()',start)
owner=text[start:end]
src=(root/'tests/native_managed_rejoin_runner.inc').read_text().replace('/*NATIVE_RUNNER*/',owner)
with tempfile.TemporaryDirectory(prefix='oxrmp-native-managed-rejoin-') as name:
    path=pathlib.Path(name);cpp=path/'runner.cpp';cpp.write_text(src);exe=path/'runner'
    core=[str(root/'core/src'/file) for file in ('session.cpp','protocol.cpp','replica.cpp','personal_profile_store.cpp')]
    subprocess.run([args.compiler,*shlex.split(args.flags),'-I'+str(root/'adapters/openxray16'),'-I'+str(root/'core/include'),str(cpp),*core,'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
