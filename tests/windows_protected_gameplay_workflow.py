#!/usr/bin/env python3
"""Owner-only encrypted transport must never become public plaintext kit distribution."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
w=(root/'.github/workflows/windows-game-playtest.yml').read_text(encoding='utf-8-sig')
p=(root/'tools/package-native-host-contact-protected.ps1').read_text(encoding='utf-8-sig')
assert 'on:\n  workflow_dispatch:' in w and not any(x in w for x in ('\n  push:', '\n  pull_request:', '\n  schedule:'))
assert w.count('upload-artifact@')==1 and 'path: protected-playtest-output/*.7z' in w
assert w.index('Require owner-only archive password')<w.index('-DevelopmentOnly -StageLocalKit')<w.index('package-native-host-contact-protected.ps1')<w.index('upload-artifact@')
assert w.count('${{ secrets.OXRMP_PLAYTEST_PASSWORD }}')==2
assert 'NATIVE-HOST-CONTACT.json' in p and '$m.Source -cne $commit' in p and 'Get-FileHash' in p and 'ReparsePoint' in p
assert 'patches/xpatch_openxray_plus.db' in p and 'bin/xrPhysics.dll' in p and 'LICENSE_SCOPE.md' in p
assert "$inputs=@($seen.Keys | Sort-Object)+$extra" in p and "'-t7z','-mhe=on'" in p and "('-p'+$secret)" in p
assert "'t','-bso0','-bsp0','-bse0',('-p'+$wrong)" in p and 'if($LASTEXITCODE -eq 0){throw' in p
assert 'Remove-Item -LiteralPath $archive -Force' in p
assert 'Compress-Archive' not in p and 'upload-artifact' not in p
assert 'Write-Host $secret' not in p and 'Write-Output $secret' not in p
print('WINDOWS_PROTECTED_GAMEPLAY_WORKFLOW_OK manual exact matched kit, encrypted artifact only, owner password required, no game launch or retail assets')
# GitHub's pwsh wrapper propagates $LASTEXITCODE. The deliberate rejected
# password probe is the last native command and must not poison success.
assert p.rstrip().endswith('exit 0'), 'Successful encrypted package must explicitly return zero after the rejected-password probe'
assert p.index("if($LASTEXITCODE -eq 0){throw") < p.index('OXRMP_PROTECTED_PLAYTEST_PACKAGE_OK') < p.rindex('exit 0')
assert p.count('exit 0') == 1
print('WINDOWS_PROTECTED_GAMEPLAY_EXIT_OK explicit success only after successful integrity verification and rejection of wrong password')
# The staged filesystem configuration determines which game assets are mounted.
# Require its exact digest before encrypting the package, not just presence.
assert '$m.FsgameSha256' in p and "Join-Path $stage 'fsgame.ltx'" in p
assert 'Kit filesystem configuration validation failed.' in p
# Existing older artifacts coexist in Downloads. The archive identifies the
# exact native epoch AND immutable source revision; no label guessed by CI.
stage=(root/'tools/stage-native-host-contact-local.ps1').read_text(encoding='utf-8-sig')
assert 'function Get-OxrNativeKitProtocol' in stage
assert 'core/include/oxrmp/checkpoint_transfer.hpp' in stage and 'core/include/oxrmp/motion.hpp' in stage
assert 'NativeEpoch=$contract.NativeEpoch' in stage and 'WireVersion=$contract.WireVersion' in stage
assert 'Get-OxrNativeKitProtocol $root' in p and '$m.NativeEpoch -cne $contract.NativeEpoch' in p
assert '$m.WireVersion -ne $contract.WireVersion' in p
assert "'OXRMP-gameplay-x64-'+$contract.NativeEpoch+'-'+$commit.Substring(0,12)+'.7z'" in p
