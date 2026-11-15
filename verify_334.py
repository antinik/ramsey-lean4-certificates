
import subprocess
import os
import sys

def run_lean_verification(csv_path: str = "witness_334.csv", template_path: str = "Certificate334.lean"):
    if not os.path.exists(csv_path):
        print(f"[ERR] Файл {csv_path} не найден.")
        sys.exit(1)

    with open(csv_path, "r") as f:
        rows = [line.strip().split(",") for line in f if line.strip()]

    n = len(rows)
    lean_array = "#[\n  " + ",\n  ".join(["#[" + ", ".join(r) + "]" for r in rows]) + "\n]"

    with open(template_path, "r") as f:
        code = f.read()

    code = code.replace("{{NUM_VERTICES}}", str(n)).replace("{{COLOR_MATRIX_DATA}}", lean_array)
    with open("Verify334.lean", "w") as f:
        f.write(code)

    print("[*] Запуск компилятора Lean 4...")
    proc = subprocess.run(["lean", "Verify334.lean"], capture_output=True, text=True)
    if proc.returncode == 0:
        print(f"[SUCCESS] LEAN 4 ПОДТВЕРДИЛ ДОКАЗАТЕЛЬСТВО! R(3, 3, 4) >= {n + 1}!")
    else:
        print(f"[FAIL] Ошибка верификации:\n{proc.stdout + proc.stderr}")

if __name__ == "__main__":
    run_lean_verification()
