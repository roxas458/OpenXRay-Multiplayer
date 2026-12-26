"""Insert the opt-in fixed-name local VFS diagnostic into the existing console image."""


def console_source(data):
    nl = b'\r\n' if b'\r\n' in data else b'\n'
    anchor = b'string_path g_last_saved_game;'
    registration = b'    CMD1(CCC_MemStats, "stat_memory");'
    if data.count(anchor) != 1 or data.count(registration) != 1:
        raise ValueError('Unexpected pinned console export anchors')
    data = data.replace(anchor, b'#include "surge_source_export_native.hpp"' + nl + b'#include "sleep_source_export_native.hpp"' + nl + nl + anchor, 1)
    return data.replace(registration, registration + nl + b'    CMD1(CCC_OXRMPExportSurgeSource, "oxrmp_export_surge_source");' + nl + b'    CMD1(CCC_OXRMPExportSleepSource, "oxrmp_export_sleep_source");', 1)
