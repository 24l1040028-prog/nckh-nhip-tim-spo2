# -*- coding: utf-8 -*-
# Gan vao platformio.ini qua extra_scripts: moi lan `pio run` thi so
# docs/firmware-spec.md voi code. Chi in canh bao, KHONG lam hong build.
import os
import sys

Import("env")  # noqa: F821  (ham cua PlatformIO/SCons)

sys.path.insert(0, os.path.join(env["PROJECT_DIR"], "cong_cu"))  # noqa: F821
try:
    import kiem_tra_spec
    kiem_tra_spec.in_ket_qua(kiem_tra_spec.kiem_tra())
except Exception as e:  # khong bao gio de script nay chan build
    print("[kiem_tra_spec] Bo qua kiem tra (loi script: %s)" % e)
