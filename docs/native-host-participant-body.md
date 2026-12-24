# Actual ordinary host physics body bootstrap (explicit native development source)

This adds an exact native physical-body transaction for the previously verified real host CActor/controller/model/CForm/AI location, using the existing **ordinary running** native host solver. It deliberately remains a private **static-contact bootstrap**, not playable co-op or permission for guest gameplay. A managed Registry claim from the separate verified participant Book is required before invoking the private host owner. No stock spawn, LOCAL/ASPLAYER, script admission, generic actor lookup, stock Game or Ready is enabled here.

## Explicit scope / stock frame owner

Additional source option `--native-guest-host-body-fixture` requires `--native-guest-host-resources-fixture` and its full matched prerequisites. It changes xrPhysics and requires a complete matched source build. No shipped Windows overlay, launcher, manifest or current Linux host-resource helper accepts this new active-body option yet. Do not mix engine libraries or use this as a release.

The host must explicitly opt in to all previous direct-single native preparation/runtime/participant/resource development scopes and `OXRMP_HOST_NATIVE_PARTICIPANT_BODY_FIXTURE=1`. Before ordinary direct-single stock world creation only this explicit fixture selects the same-thread native physics frame (`mt=false`). Ordinary Solo/Free Play and unrelated game sessions retain actual configured stock threading. The actual `CPHWorld` registration records whether it registered the ordinary vs MT sequence and which native thread performed it; the private host body requires this exact registered non-MT world, current actual ObjectSpace/ObjectList, not PreparedOnly, not processing/frozen. A mutable `psDeviceFlags` read after initialization is not evidence.

## Transaction and genuine solve

- Registry must first install the private deny-only managed `guest_story` Book for the exact actual protected CActor, independent CSE/client/binding and two actor/controller resource marks. It then invokes private `HostParticipant::activate_body` with that exact independent managed role mark. Registry/Book wiring is owned separately; this patch by itself does not activate a live body or publish an OV4 role grant.
- Recheck actual owner, local stock condition config (all required and optional keys, finite native values, actual four threshold ordering and nonzero zones), then perform genuine stock `CActorCondition::LoadCondition("actor")` on the distinct actor. Do not call generic CActor Load/reinit or difficulty/HUD/Lua story singleton.
- Use validated actual installed standing box/restrictors, local material, real mass/air/jump and current accepted host foot. Reuse the pinned actual CDB conservative standing-volume and floor-ring triangle proof against the exact running host geometry (not the empty PreparedOnly world). Reject invalid materials/triangle vertices and conservative overlap in actual current physics spatial query; never relocate or accept peer coordinates.
- `CPHWorld` owns one exact ordinary native hostbody pointer/owner and transaction phase. It admits the actual existing CPHActorCharacter to the native deferred stock CreateCore, builds native ODE body/space/restrictors and exact dimensions, applies approved foot before stock active/spatial registration, then verifies actual native list/physical node/owner and stock geometry. Mint active body lifetime mark only after that succeeds. There is no `Step()` call, fake solver counter or manual body teleport.
- Before full script/dynamic role proof, the exact host bootstrap body's dynamic object/object pair contact path exits before stock object callbacks, dynamic contact creation and island merge, including motion rays routed through NearCallback. Actual ordinary static CDB contact/ODE solving remains active; static contact effects are disabled for the new body. This is a conservative neutral provisioning phase, not proper collision between players/NPCs and not gameplay movement eligibility.
- The next actual ordinary stock solver frame advances the real world step number. Readback requires a step strictly newer than actual body creation, exact still registered native owner/body and actual ODE position/velocity within native bounds. No guessed pose or elapsed-time surrogate. Host Motion owns the first actual neutral step and updates the same real CActor root/cache; `HostParticipant::observe_body` independently verifies the same actual native sample and updates the real CForm/AI location. Existing CDB pending poses are refused after actual physical ownership; the separate Registry must compare/route only the actual solved sample and exact step. No full guest gameplay/OV4 action grant may be produced from this static-only body.
- On revocation, cancel the managed role/controller before exact native body inverse. Remove recently-disabled membership if any, destroy actual native restrictors/space/island/body, verify list/physical node cleared, retire active body mark; only then destroy CForm, skin, graph location and actual actor, then CSE/client and registry marks. Do not require a live role mark for the exact teardown. Stock physics-world destruction fails stop if an owned host body remains.

## Actual cold solver fixture / build path

The new optional native target `oxrmp_check_host_body_solver` uses a real stock CActor, real ordinary non-MT stock CPHWorld and its actual registered `Device.seqFrame`, actual ODE body/index on a synthetic deliberately non-origin CFORM/material floor. The production renderer-less preparation is explicitly required to **fail**. The separately linked cold test executable implements a narrowly friended test class that invokes the same private physical-geometry transaction without a retail skin only for this native physics regression; there is no alternate production caller, runtime role or Ready path. Before any real stock tick, genuine readback must fail. After a controlled initial native velocity in the cold fixture, the registered actual Device frame must advance the world step and move the native solved foot while the actor transform remains untouched. It checks exact body/map inverse. This is a genuine stock solver test, not a loaded retail host campaign or a complete active role.

```sh
python3 tools/native_host_resources_fixture_build.py source-check --host-body-development
# Fresh disposable source clone, full matched native Linux debug kit only:
python3 tools/native_host_resources_fixture_build.py linux-build --development-only --host-body-development --jobs 1
```

The explicit new body build mode requires exact body option/macros, original real persistent body and host resource/map receipts, and the precise new `oxrmp_check_host_body_solver` actual native step/movement/inverse receipt. Older Body-only and resource-only modes remain unchanged; no game is launched or distributed. Native fixture receipt is not reported until the actual executable succeeds. The exact stock body/owner source TUs were syntax-checked, but the additional linked cold solver target awaits the complete matched build in this stage.

## Limits

This intentionally does not certify native active NPC awareness, dynamic actor/door/push interaction, damage, scripts/Lua participant actor, actual item/quest actions, or stock gameplay Ready. Complete dynamic role and script/runtime lifecycle need independent actual proofs before activating any guest action or acknowledging full membership. Existing user co-op builds are unaffected. A complete retail run and true solver/readback during that run still need validation; verify actual source and native compile before attempting it.

## Зафиксированная полная нативная проверка — 24 декабря 2026

Исходники проверенного этапа: `63ed61883b2c37806ab59c7797c9ceafc4597cde`
(локальная интеграционная ревизия `126b1aa`, дерево
`b465d2a1ba06d23957de23ccbfff0cdbb4a3386c`; тот же pin OpenXRay).
Полный Linux x86_64 Debug-комплект с 11 опциями собран одним заданием;
после настройки локальных путей заголовков завершились 280/280 шагов,
включая `xr_3da`, `xrGame.so`, `xrPhysics.so` и `xrRender_GL.so`.
Восемь отдельных связанных нативных тестов дали код 0 и требуемые
фактические квитанции: actor, Game, Task Manager, physics, world
(включая удерживаемого гостя), story adopt, protected host row,
ordinary host body solver. Последний тест использовал настоящий
`Device.seqFrame` и штатный solver ODE; до шага readback отказан,
после шага реально изменилось положение нативного тела, затем проверено
точное удаление. Производственный вызов без модели закономерно отказан.

Контрольные суммы соответствующих локальных Linux файлов:
`xrGame.so` SHA-256 `c5d9cec4179f2e057a188dc28ad1155231c77f2c8fbc2f11af92d20cb63cb084`,
`xrPhysics.so` `0587d0ee097c2cc160264051196c45d7148734539f67dfd77cac39eaaabf3912`,
`xr_3da` `800b71cf78c9907ba5edd60a8409db1c38f27c6d7d549e4376d539641bc0680e`.
Это тестовый движок, не опубликованный игровой комплект. Нативный
solver подтвердён в холодной тестовой сцене; полный игровой вход,
динамические столкновения и реакции A-Life, оригинальные задания,
розничный CoP и Windows в этом запуске ещё не проверены.
