import time
Import("env")


current_utc = int(time.time())
env.Append(CPPDEFINES=[("BUILD_TIME", f"{current_utc}UL")])
