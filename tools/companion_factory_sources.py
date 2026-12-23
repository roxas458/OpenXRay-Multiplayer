"""Private source images for the opt-in lab fixture. Never rewrite the real tree."""
from pathlib import Path
import subprocess

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def stage(engine: Path, output: Path):
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise ValueError("Unexpected OpenXRay source revision")
    def source(name):
        return subprocess.check_output(["git", "-C", str(engine), "show", f"{PIN}:src/{name}"]).decode()
    def replace(src, old, new):
        if src.count(old) != 1:
            raise ValueError("Pinned factory source context changed: " + old)
        return src.replace(old, new, 1)
    hdr = source("xrGame/xrServer.h")
    at = "class xrServer : public IPureServer\n{\nprivate:"
    hdr = replace(hdr, at,
        "namespace oxrmp::companion_factory { class RegistryLab; }\n" + at +
        "\n    friend class oxrmp::companion_factory::RegistryLab; // cold isolated fixture only")
    (output / "xrServer.h").write_text(hdr)
    # The stock xrGame PCH already contains the original class. Recreate its
    # unmodified include prefix through Level.h, making the access-only friend
    # visible before the normal AFX_XRSERVER_H guard in all C++ fixture TUs.
    sx=source("xrGame/StdAfx.h").split('#include "Level.h"',1)
    lx=source("xrGame/Level.h").split('#include "xrServer.h"',1)
    if len(sx)!=2 or len(lx)!=2:
        raise ValueError("stock PCH layout changed")
    (output/"early_companion.hpp").write_text(sx[0]+lx[0]+'\n#include "xrServer.h"\n#include "StdAfx.h"\n')
    reg = source("xrServerEntities/object_factory_register.cpp")
    at = '#include "object_factory_impl.h"'
    reg = replace(reg, at, at+'\n#include "companion_factory_entry.hpp"')
    at = '    // Server Game type'
    reg = replace(reg, at, '    add(xr_new<oxrmp::companion_factory::Catalog>(*this));\n'+at)
    (output / "object_factory_register.cpp").write_text(reg)
    (output / "object_factory.cpp").write_text(source("xrServerEntities/object_factory.cpp"))
