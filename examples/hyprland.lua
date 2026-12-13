hl.bind("SUPER + period", hl.dsp.exec_cmd("emberpp --toggle --method=paste"))

hl.layer_rule({
    match = { namespace = "^emberpp$" },
    blur = true,
    ignore_alpha = 0.4,
})

hl.on("hyprland.start", function()
    hl.exec_cmd("emberpp")
end)
