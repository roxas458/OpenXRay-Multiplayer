#!/usr/bin/env python3
"""Compile exact stock SP time-setter bodies after the narrow remote-authority overlay."""
import argparse
import pathlib
import subprocess
import sys
import tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from patch_remote_authority import clock_guard, load_guard
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
def function(text, sig):
    start=text.index(sig); begin=text.index('{',start); depth=0
    for end in range(begin,len(text)):
        if text[end]=='{':depth+=1
        elif text[end]=='}':
            depth-=1
            if depth==0:return text[start:end+1]
    raise ValueError(sig)
def main():
    parser=argparse.ArgumentParser();parser.add_argument('engine',type=pathlib.Path);a=parser.parse_args()
    root=a.engine.resolve()
    def pinned(path):return subprocess.check_output(['git','-C',str(root),'show',f'{PIN}:{path}'])
    assert subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip()==PIN
    patched=clock_guard(pinned('src/xrGame/game_cl_single.cpp')).decode()
    load=load_guard(pinned('src/xrGame/Level_load.cpp')).decode()
    assert 'world_scripts(IsGameTypeSingle(), Server != nullptr)' in load
    signatures=['void game_cl_Single::SetGameTimeFactor(const float fTimeFactor)',
                'void game_cl_Single::SetEnvironmentGameTimeFactor(const float fTimeFactor)',
                'void game_cl_Single::SetEnvironmentGameTimeFactor(ALife::_TIME_ID GameTime, const float fTimeFactor)']
    source=r'''#include <cassert>
#include <cstdint>
#include <iostream>
#include "remote_authority_policy.hpp"
namespace ALife {using _TIME_ID=std::uint64_t;}
struct GameState {int writes=0;void SetGameTimeFactor(float){++writes;}void SetGameTimeFactor(ALife::_TIME_ID,float){++writes;}};
struct Server {GameState state;GameState* GetGameState(){return &state;}};
struct FakeLevel {::Server* Server=nullptr;} level;
FakeLevel& Level(){return level;}
struct FakeAlife {bool active=true;bool initialized()const{return active;}};
struct AI {bool local=true; FakeAlife a; bool get_alife()const{return local;}FakeAlife& alife(){return a;}} simulation;
AI& ai(){return simulation;}
struct game_cl_base {int local=0;void SetEnvironmentGameTimeFactor(float){++local;}void SetEnvironmentGameTimeFactor(ALife::_TIME_ID,float){++local;}};
struct game_cl_Single:game_cl_base {using inherited=game_cl_base;void SetGameTimeFactor(float);void SetEnvironmentGameTimeFactor(float);void SetEnvironmentGameTimeFactor(ALife::_TIME_ID,float);};
'''
    source+='\n'.join(function(patched,s) for s in signatures)
    source+=r'''
int main(){game_cl_Single g;Server host;level.Server=&host;
    g.SetGameTimeFactor(1.f);g.SetEnvironmentGameTimeFactor(2.f);g.SetEnvironmentGameTimeFactor(42,3.f);assert(host.state.writes==3&&g.local==0);
    simulation.local=false;g.SetEnvironmentGameTimeFactor(4.f);g.SetEnvironmentGameTimeFactor(43,5.f);assert(host.state.writes==3&&g.local==2);
    // Remote-only SP client: no local host server, even if AI initialization is transient.
    level.Server=nullptr;for(bool local:{false,true}){simulation.local=local;g.SetGameTimeFactor(6.f);g.SetEnvironmentGameTimeFactor(7.f);g.SetEnvironmentGameTimeFactor(44,8.f);}
    assert(host.state.writes==3&&g.local==2);std::cout<<"PINNED_REMOTE_CLOCK_POLICY_OK\n";
}'''
    with tempfile.TemporaryDirectory(prefix='oxr-native-clock-') as tmp:
        src=pathlib.Path(tmp)/'proof.cpp';exe=pathlib.Path(tmp)/'proof';src.write_text(source)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Wpedantic','-Werror','-I'+str(ROOT/'adapters/openxray16'),str(src),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
if __name__=='__main__':main()
