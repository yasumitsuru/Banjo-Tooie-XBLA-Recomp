"""Carimbo do codigo gerado (Missao 01 do plano RexLiveless): o build nao pode usar, sem avisar,
um banjotooie-recomp/generated/ feito por outro gerador ou a partir de outras entradas.

  python -I tools/check_generated.py write   # depois do codegen (tools/build_port.cmd codegen)
  python -I tools/check_generated.py check   # antes de compilar (tools/build_native.cmd)

Entradas do codegen conferidas (SHA-256): o gerador rexglue.exe, o manifesto
banjotooie_manifest.toml e os arquivos que ele inclui (overrides.toml, pc_hooks.toml) e o
default.xex apontado pelo manifesto (file_path, relativo a banjotooie-recomp/).
O carimbo fica em banjotooie-recomp/generated/codegen_stamp.json (fora do Git, como generated/).
Saida 0 = ok; 13 = sem carimbo ou entradas diferentes (rode tools\\build_port.cmd codegen).
BANJO_ALLOW_STALE_GENERATED=1 transforma o 13 em aviso (so para investigacao).
"""
import hashlib
import json
import os
import re
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent.parent
RECOMP = APP / "banjotooie-recomp"
STAMP = RECOMP / "generated" / "codegen_stamp.json"
REXGLUE = APP / "rexglue-sdk" / "out" / "win-amd64" / "rexglue.exe"


def sha(p: Path) -> str:
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def inputs() -> dict:
    manifest = RECOMP / "banjotooie_manifest.toml"
    text = manifest.read_text(encoding="utf-8")
    m = re.search(r'^\s*file_path\s*=\s*"([^"]+)"', text, re.M)
    inc = re.search(r'^\s*includes\s*=\s*\[([^\]]*)\]', text, re.M)
    files = {"rexglue.exe": REXGLUE}
    # O codegen grava sdk_version no proprio manifesto: essa linha nao entra no carimbo.
    norm = re.sub(r'^\s*sdk_version\s*=.*$', "", text, flags=re.M).encode("utf-8")
    out = {"banjotooie_manifest.toml (sem sdk_version)": hashlib.sha256(norm).hexdigest()}
    if inc:
        for name in re.findall(r'"([^"]+)"', inc.group(1)):
            files[name] = RECOMP / name
    if m:
        files["default.xex"] = (RECOMP / m.group(1)).resolve()
    for k, p in files.items():
        out[k] = sha(p) if p.exists() else "AUSENTE"
    return out


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else "check"
    if mode == "clear":
        # Antes do codegen: um codegen que falhe no meio nao pode deixar o carimbo antigo valendo.
        if STAMP.exists():
            STAMP.unlink()
            print(f"[generated] carimbo antigo removido: {STAMP.relative_to(APP)}")
        return 0
    now = inputs()
    if mode == "write":
        STAMP.parent.mkdir(parents=True, exist_ok=True)
        STAMP.write_text(json.dumps({"versao": 1, "entradas": now}, indent=1), encoding="utf-8")
        print(f"[generated] carimbo gravado: {STAMP.relative_to(APP)}")
        return 0
    allow = os.environ.get("BANJO_ALLOW_STALE_GENERATED") == "1"
    if not STAMP.exists():
        print("[generated] ERRO: codigo gerado sem carimbo (feito antes da Missao 01 ou a mao).")
        print("            Rode tools\\build_port.cmd codegen para gerar e carimbar.")
        return 0 if allow else 13
    old = json.loads(STAMP.read_text(encoding="utf-8")).get("entradas", {})
    diff = [k for k in sorted(set(old) | set(now)) if old.get(k) != now.get(k)]
    if not diff:
        print("[generated] OK: codigo gerado corresponde ao gerador, ao manifesto e ao default.xex atuais")
        return 0
    print("[generated] ERRO: codigo gerado desatualizado; mudaram: " + ", ".join(diff))
    print("            Rode tools\\build_port.cmd codegen (ou sdk + codegen se o gerador mudou).")
    return 0 if allow else 13


if __name__ == "__main__":
    sys.exit(main())
