from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "tools" / "env_selftest" / "main.cpp"

if not MAIN.is_file():
    raise AssertionError("tools/env_selftest/main.cpp is missing")

source = MAIN.read_text(encoding="utf-8")

config_names = (
    "kp",
    "ki",
    "kd",
    "mortor_kp",
    "mortor_ki",
    "mortor_kd",
    "start",
    "showImg",
    "destfps",
    "foresee",
    "saveImg",
    "speed",
    "servoMid",
)
for name in config_names:
    if f'"{name}"' not in source:
        raise AssertionError(f"configuration name is missing: {name}")

required_tokens = (
    "CV_VERSION_MAJOR",
    "CV_VERSION_MINOR",
    "cv::getVersionString",
    "cv::cvtColor",
    "[INFO]",
    "[PASS]",
    "[FAIL]",
    "SELFTEST_RESULT=PASS",
    "SELFTEST_RESULT=FAIL",
    "checkDirectoryWrite",
    "checkConfigFile",
)
for token in required_tokens:
    if token not in source:
        raise AssertionError(f"self-test contract token is missing: {token}")

for forbidden in (
    "/dev/",
    "/sys/",
    "GPIO",
    "PwmController",
    "MotorController",
    "VideoCapture",
    "common_lib",
):
    if forbidden in source:
        raise AssertionError(f"hardware access is forbidden: {forbidden}")

print("ENV_SELFTEST_CONTRACT=PASS")
