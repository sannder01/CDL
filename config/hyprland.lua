-- CDL: example Hyprland (Lua config) setup.
-- Add this to your config (for example at the end of ~/.config/hypr/hyprland.lua).

local cdl_dir = os.getenv("HOME") .. "/.local/share/cdl"

-- 1. Load the plugin on startup (rebuilds itself after Hyprland updates)
hl.on("hyprland.start", function()
    hl.exec_cmd(cdl_dir .. "/load.sh")
end)

-- 2. Ghost terminal: a small floating dropdown terminal, hidden from screen capture.
--    SUPER + ` shows/hides it; the first press starts it.
local ghost_class = "ghost-term"
local terminal    = "foot --app-id " .. ghost_class -- kitty: "kitty --class " .. ghost_class

hl.window_rule({
    match           = { class = ghost_class },
    float           = true,
    no_screen_share = true,                                 -- the important part
    size            = "(monitor_w*0.45) (monitor_h*0.4)",
    move            = "(monitor_w*0.275) (monitor_h*0.06)",
    workspace       = "special:ghost",
})

hl.bind("SUPER + grave", function()
    for _, w in ipairs(hl.get_windows() or {}) do
        if w.class == ghost_class then
            return hl.dispatch(hl.dsp.workspace.toggle_special("ghost"))
        end
    end
    hl.dispatch(hl.dsp.exec_cmd(terminal, { workspace = "special:ghost" }))
end)

-- 3. Private stash: any window moved here is hidden from screen capture.
--    SUPER + H shows/hides it, SUPER + ALT + H moves the active window there.
hl.window_rule({ match = { workspace = "special:private" }, no_screen_share = true })
hl.bind("SUPER + H", hl.dsp.workspace.toggle_special("private"))
hl.bind("SUPER + ALT + H", hl.dsp.window.move({ workspace = "special:private" }))
