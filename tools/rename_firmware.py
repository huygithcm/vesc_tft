# PlatformIO post-build hook: name the binary after the panel it targets, so the
# two variants stay distinguishable once copied out of .pio/build/.
Import("env")
env.Replace(PROGNAME=env.GetProjectOption("custom_prog_name", "firmware"))
