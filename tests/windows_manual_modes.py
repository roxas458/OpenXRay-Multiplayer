#!/usr/bin/env python3
"""User-started Windows workflow: keep overlay and matched validation isolated."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
# The user, not a branch update, starts every workflow in this repository.
# Keep the trigger declaration in the explicit multiline format, and reject
# additional events even for newly-added workflows.
for path in sorted((root/'.github/workflows').glob('*.y*ml')):
    content=path.read_text(encoding='utf-8-sig')
    block=re.search(r'^on:[ \t]*$\n((?:[ \t].*\n|\n)*)',content,re.M)
    assert block is not None, f'Manual trigger declaration missing: {path.name}'
    triggers=re.findall(r'^  ([a-zA-Z_]+):',block.group(1),re.M)
    assert triggers == ['workflow_dispatch'], f'Nonmanual trigger in {path.name}: {triggers}'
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
