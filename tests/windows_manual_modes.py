#!/usr/bin/env python3
"""User-started Windows workflow: keep overlay and matched validation isolated."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
workflow=(root/'.github/workflows/windows-native.yml').read_text(encoding='utf-8-sig')
header=workflow.split('permissions:',1)[0]
assert 'workflow_dispatch:' in header and all(x not in header for x in ('push:', 'pull_request:', 'schedule:'))
assert 'default: overlay' in header and 'matched-validation' in header and 'core-regression' in header,'Manual user choice missing'
assert "if: inputs.mode == 'overlay' || inputs.mode == ''" in workflow
assert "if: inputs.mode == 'matched-validation'" in workflow
assert "if: inputs.mode == 'core-regression' || inputs.mode == 'matched-validation'" in workflow
assert workflow.count('upload-artifact@')==1
assert workflow.index('upload-artifact@')<workflow.index('  matched-contact-compile:')
assert 'build-native-host-contact.ps1 -DevelopmentOnly' in workflow and '-StageLocalKit' not in workflow
print('WINDOWS_MANUAL_MODES_OK no automatic trigger, manual overlay artifact or distinct native/core verification')
