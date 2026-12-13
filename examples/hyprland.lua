hl.bind("SUPER + period", hl.dsp.exec_cmd("emoji-picker --toggle"))

hl.layer_rule({
    match = { namespace = "^emoji-picker$" },
    blur = true,
    ignore_alpha = 0.4,
})

hl.on("hyprland.start", function()
    hl.exec_cmd("emoji-picker")
end)
