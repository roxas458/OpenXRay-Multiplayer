"""Minimal matched-source hook of the pinned upstream original sleep dialog."""
def edits(engine):
    path=engine/'res/gamedata/scripts/ui_sleep_dialog.script'
    data=path.read_bytes()
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    def replace(before,after):
        nonlocal data
        old=before.replace(b'\n',nl);new=after.replace(b'\n',nl)
        if data.count(old)!=1:raise SystemExit("Unexpected pinned original sleep UI context")
        data=data.replace(old,new,1)
    replace(b'local sleep_control = nil',b'''local sleep_control = nil
-- OXRMP only retains one authorized native shared dream phase. A retired
-- phase ignores duplicate stock camera callbacks; a new explicit button
-- may start a new phase. Ordinary solo sleeps use the original path.
local oxrmp_dream = nil''')
    replace(b'''function sleep_dialog:Update()
\tCUIScriptWnd.Update(self)''',b'''-- Reuse the original CUI3tButton text control; no new dialog or stock XML.
function sleep_dialog:OXRMP_UpdateSleepStatus()
\tlocal status = level.oxrmp_sleep_status(self.time_track:GetIValue(), self.btn_sleep:GetFont())
\tif status and status ~= "" then
\t\tif self.oxrmp_original_sleep_text == nil then
\t\t\tself.oxrmp_original_sleep_text = self.btn_sleep:GetText() or ""
\t\tend
\t\tif self.oxrmp_visible_sleep_status ~= status then
\t\t\tself.btn_sleep:SetText(status)
\t\t\tself.oxrmp_visible_sleep_status = status
\t\tend
\telseif self.oxrmp_original_sleep_text ~= nil then
\t\t-- Explicit Solo mode again: restore exactly the existing stock label.
\t\tself.btn_sleep:SetText(self.oxrmp_original_sleep_text)
\t\tself.oxrmp_original_sleep_text = nil
\t\tself.oxrmp_visible_sleep_status = nil
\tend
end

function sleep_dialog:Update()
\tCUIScriptWnd.Update(self)
\tself:OXRMP_UpdateSleepStatus()''')
    replace(b'''function sleep_dialog:OnButtonSleep()
\tself:HideDialog()''',b'''function sleep_dialog:OnButtonSleep()
\t-- Reconsult the native one-shot gate on explicit clicks: a verified
\t-- stock world load may retire a camera phase without its callback.
\tlocal hours = self.time_track:GetIValue()
\tlocal decision = level.oxrmp_sleep_request(hours)
\tif decision ~= 1 and decision ~= 2 then
\t\tself:OXRMP_UpdateSleepStatus()
\t\tprintf("OXRMP: shared sleep not ready; both players must be in the same sleep area and consent.")
\t\treturn
\tend
\tif decision == 2 then
\t\toxrmp_dream = { hours = hours, phase = 1 }
\telse
\t\toxrmp_dream = nil
\t\tself:OXRMP_UpdateSleepStatus()
\tend
\tself:HideDialog()''')
    replace(b'''function sleep_dialog:OnButtonCancel()
\tself:HideDialog()''',b'''function sleep_dialog:OnButtonCancel()
\tlevel.oxrmp_sleep_cancel()
\tself:HideDialog()''')
    replace(b'''function sleep_dialog:OnMessageBoxOk()
\tdb.actor:give_info_portion''',b'''function sleep_dialog:OnMessageBoxOk()
\tlevel.oxrmp_sleep_cancel()
\tdb.actor:give_info_portion''')
    replace(b'''\t\tif bind == key_bindings.kQUIT then
\t\t\tself:HideDialog()''',b'''\t\tif bind == key_bindings.kQUIT then
\t\t\tlevel.oxrmp_sleep_cancel()
\t\t\tself:HideDialog()''')
    replace(b'''function dream_callback()
\tlevel.add_cam_effector''',b'''function dream_callback()
\tlocal shared = oxrmp_dream
\tif shared then
\t\tif shared.phase ~= 1 then return end
\t\tshared.phase = 2
\t\t-- The original dialog may finalize after HideDialog. The confirmed
\t\t-- native vote already owns these hours; revalidate that transaction,
\t\t-- never borrow a retired or newly opened slider in the camera callback.
\t\tif not level.oxrmp_sleep_time_begin(shared.hours) then
\t\t\tshared.phase = 3
\t\t\tdream_callback2()
\t\t\treturn
\t\tend
\tend
\tlevel.add_cam_effector''')
    replace(b'''\tlocal hours = sleep_control.time_track:GetIValue()
\tlevel.change_game_time(0,hours,0)''',b'''\tlocal hours = shared and shared.hours or sleep_control.time_track:GetIValue()
\tlevel.change_game_time(0,hours,0)
\tif shared then
\t\tlocal complete = level.oxrmp_sleep_time_end(hours)
\t\tshared.phase = 3
\t\tif not complete then return end
\tend''')
    replace(b'''function dream_callback2()
\txr_effects.enable_ui''',b'''function dream_callback2()
\tlocal shared = oxrmp_dream
\tif shared then
\t\tif shared.phase ~= 3 then return end
\t\tshared.phase = 4
\tend
\txr_effects.enable_ui''')
    replace(b'''\tdisable_info("actor_is_sleeping")
\tdisable_info("sleep_active")
end''',b'''\tdisable_info("actor_is_sleeping")
\tdisable_info("sleep_active")
\tif shared then level.oxrmp_sleep_finish() end
end''')
    return {path:data}
