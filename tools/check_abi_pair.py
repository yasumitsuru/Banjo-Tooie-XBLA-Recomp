"""Confere se banjotooie.exe e rexruntime.dll sao do MESMO build antes de empacotar (Missao 03).

A Missao 03 mudou a ABI do SDK (destrutor virtual do ImGuiDialog, membros novos em KernelState e
Runtime). Um exe velho com uma DLL nova (ou o contrario) pode carregar e corromper memoria em silencio
quando so o layout muda; quando o NOME decorado muda (como o destrutor, Q -> U), o Windows recusa o
carregamento. Este verificador antecipa essa recusa: todo simbolo que o exe importa do rexruntime.dll
tem de existir nos exports da DLL que vai junto. Le os cabecalhos PE direto (sem ferramentas externas).

Uso: python -I tools/check_abi_pair.py <banjotooie.exe> <rexruntime.dll>
Saida: 0 = par coerente; 1 = imports sem export correspondente (lista os primeiros); 2 = erro de leitura.
"""
import struct
import sys


def read_pe(path):
    data = open(path, "rb").read()
    if data[:2] != b"MZ":
        raise ValueError(f"{path}: nao e PE")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError(f"{path}: assinatura PE ausente")
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    dd = opt + (112 if magic == 0x20B else 96)
    secs = []
    for i in range(nsec):
        s = opt + opt_size + 40 * i
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
        secs.append((va, max(vsize, rawsize), rawptr))

    def off(rva):
        for va, size, raw in secs:
            if va <= rva < va + size:
                return raw + (rva - va)
        raise ValueError(f"RVA 0x{rva:x} fora das secoes")

    def cstr(rva):
        o = off(rva)
        return data[o:data.index(b"\0", o)].decode("latin-1")

    dirs = [struct.unpack_from("<II", data, dd + 8 * i) for i in range(16)]
    return data, off, cstr, dirs, magic == 0x20B


def exports(path):
    data, off, cstr, dirs, _ = read_pe(path)
    rva, size = dirs[0]
    if not rva:
        return set()
    o = off(rva)
    n_names, names_rva = struct.unpack_from("<I", data, o + 24)[0], struct.unpack_from("<I", data, o + 32)[0]
    base = off(names_rva)
    return {cstr(struct.unpack_from("<I", data, base + 4 * i)[0]) for i in range(n_names)}


def imports_from(path, dll):
    data, off, cstr, dirs, pe64 = read_pe(path)
    rva, _ = dirs[1]
    out = set()
    o = off(rva)
    while True:
        oft, _, _, name_rva, ft = struct.unpack_from("<IIIII", data, o)
        if not name_rva:
            break
        if cstr(name_rva).lower() == dll.lower():
            t = off(oft or ft)
            step, flag = (8, 1 << 63) if pe64 else (4, 1 << 31)
            while True:
                v = struct.unpack_from("<Q" if pe64 else "<I", data, t)[0]
                if not v:
                    break
                if not v & flag:  # por nome (os por ordinal nao existem neste build)
                    out.add(cstr((v & 0x7FFFFFFF) + 2))
                t += step
        o += 20
    return out


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    exe, dll = sys.argv[1], sys.argv[2]
    try:
        need = imports_from(exe, "rexruntime.dll")
        have = exports(dll)
    except (OSError, ValueError, struct.error) as e:
        print(f"[abi] erro lendo os binarios: {e}")
        return 2
    missing = sorted(need - have)
    if missing:
        print(f"[abi] INCOERENTE: {len(missing)} de {len(need)} simbolos que o exe importa nao existem na DLL"
              " (exe e DLL de builds diferentes). Primeiros:")
        for m in missing[:10]:
            print("   ", m)
        return 1
    print(f"[abi] OK: os {len(need)} imports do exe existem nos {len(have)} exports do rexruntime.dll")
    return 0


if __name__ == "__main__":
    sys.exit(main())
