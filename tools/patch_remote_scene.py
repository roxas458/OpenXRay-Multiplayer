"""Read-only registration lifetime witnesses. Do not change stock slot contents or flags."""
from patch_remote_authority import edit
def gameobject(data):
    data=edit(data,b'#include "GameObject.h"',b'#include "GameObject.h"\n#include "remote_scene_native.inc"')
    data=edit(data,b'''    if (!demo_spectator)
        g_pGameLevel->Objects.net_Register(this);''',b'''    if (!demo_spectator)
    {
        oxrmp::remote_scene::before(g_pGameLevel->Objects,E,this);
        g_pGameLevel->Objects.net_Register(this);
        oxrmp::remote_scene::after(g_pGameLevel->Objects,this);
    }''')
    return edit(data,b'        g_pGameLevel->Objects.net_Unregister(this);',
                b'        oxrmp::remote_scene::unregistering(g_pGameLevel->Objects,this);\n        g_pGameLevel->Objects.net_Unregister(this);')
def spawn(data):
    data=edit(data,b'#include "pch_script.h"',b'#include "pch_script.h"\n#include "remote_scene_hooks.hpp"')
    data=edit(data,b'    IGameObject* O = Objects.Create(E->s_name.c_str());',
        b'    IGameObject* O = Objects.Create(E->s_name.c_str());\n    oxrmp::remote_scene::created(Objects,E,O);')
    data=edit(data,b'    if (0 == O || (!O->net_Spawn(E)))\n    {',
        b'    if (0 == O || (!O->net_Spawn(E)))\n    {\n        oxrmp::remote_scene::cancel_source(E);')
    return edit(data,b'''    else
    {
        if (!GEnv.isDedicatedServer)
            client_spawn_manager().callback(O);''',b'''    else
    {
        oxrmp::remote_scene::completed(Objects,E,O);
        if (!GEnv.isDedicatedServer)
            client_spawn_manager().callback(O);''')
def level(data,method):
    data=edit(data,b'#include "runtime_api.hpp"',b'#include "runtime_api.hpp"\n#include "remote_scene_hooks.hpp"')
    marker=method+b'\n{\n    oxrmp::runtime::shutdown();'
    return edit(data,marker,method+b'\n{\n    oxrmp::remote_scene::level_gone(this);\n    oxrmp::runtime::shutdown();')
