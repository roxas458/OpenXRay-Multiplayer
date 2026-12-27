#!/usr/bin/env python3
"""Source-only launcher regression: distinct four-player test copies and identities."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/start-native-host-contact.ps1').read_text()
assert '[string[]]$AdditionalClientRoots' in s and '[ValidateRange(1,3)][int]$GuestIndex' in s
assert 'function Get-OxrContactLayout' in s and 'Test-OxrOverlap $existing.Root $pair.Roles[1].Root' in s
assert 'function Initialize-OxrContactParty' in s and 'Format=3' in s
assert "Write-OxrNew (Join-Path $sessionDir 'guest.party')" in s
assert "Write-OxrNew (Join-Path $sessionDir 'guest.member')" in s
assert 'function Read-OxrContactParty' in s and 'guest.party' in s and 'GuestMembers' in s
assert '$p.GuestMembers[$guestIndex-1]' in s and "OXRMP_LOCAL_MEMBER_ID" in s
assert "$a.Mode+'-'+$a.GuestIndex+'.lock'" in s
assert 'foreach($guest in @($p.Roles | Select-Object -Skip 1))' in s
assert 'Multi-guest sessions require managed supplies' in s
print('CONTACT_FOUR_PLAYER_LAUNCHER_SOURCE_OK separate local roots, private profiles, marker roster and client lock/environment')
