"""json_escape_scan - Deterministic JSON record scan, byte-class LUT dispatch,
escape length estimation, and signed integer field aggregation (Python).
Usage: python3 main.py [N] (default N = 1000000)
"""
import sys

POOL_SIZE = 2048
MASK56 = 0x00FFFFFFFFFFFFFF


def _make_cls_table():
    tbl = [11] * 256
    for b in range(0x20):
        tbl[b] = 4
    for b in (0x08, 0x09, 0x0A, 0x0C, 0x0D):
        tbl[b] = 3
    tbl[ord('"')] = 1
    tbl[ord("\\")] = 2
    for ch in b"{}[]:,":
        tbl[ch] = 5
    tbl[ord(" ")] = 6
    for b in range(ord("0"), ord("9") + 1):
        tbl[b] = 7
    tbl[ord("-")] = 8
    for b in range(ord("A"), ord("Z") + 1):
        tbl[b] = 9
    for b in range(ord("a"), ord("z") + 1):
        tbl[b] = 9
    tbl[ord("_")] = 9
    for b in range(0x80, 0x100):
        tbl[b] = 10
    return tuple(tbl)


CLS_TABLE = _make_cls_table()


def build_pool():
    esc_chars = b'"\\ntrbf/'
    punct_chars = b"{}[]:, -"
    pool = []
    rng = 987654321

    for _ in range(POOL_SIZE):
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        id_val = rng % 100000
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        score_val = (rng % 2001) - 1000
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        msg_len = 8 + (rng % 24)
        rec = bytearray(f'{{"id":{id_val},"v":{score_val},"m":"'.encode("ascii"))

        for _ in range(msg_len):
            rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
            t = rng % 100
            rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
            if t < 6:
                rec.append(92)
                rec.append(esc_chars[rng & 7])
            elif t < 11:
                rec.append(rng & 0x1F)
            elif t < 16:
                rec.append(0xC3)
                rec.append(0x80 + (rng & 0x3F))
            elif t < 24:
                rec.append(punct_chars[rng & 7])
            elif t < 42:
                rec.append(48 + (rng % 10))
            else:
                c = rng % 52
                rec.append(97 + c if c < 26 else 65 + (c - 26))
        rec.extend(b'"}')
        pool.append(bytes(rec))
    return pool


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1000000
    pool = build_pool()
    cls_table = CLS_TABLE
    mask56 = MASK56

    esc_needed = 0
    esc_seqs = 0
    tokens = 0
    out_bytes = 0
    val_sum = 0
    chk = 0

    for i in range(n):
        rec = pool[((i * 131) + (i >> 4)) & 2047]
        in_str = False
        escaped = False
        in_num = False
        num_neg = False
        num_acc = 0
        rchk = 0

        for b in rec:
            cls = cls_table[b]
            rchk = (rchk * 31 + cls) & mask56

            if in_str:
                if escaped:
                    escaped = False
                    out_bytes += 1
                elif cls == 1:
                    in_str = False
                elif cls == 2:
                    escaped = True
                    esc_seqs += 1
                    esc_needed += 1
                    out_bytes += 2
                elif cls == 3:
                    esc_needed += 1
                    out_bytes += 2
                elif cls == 4:
                    esc_needed += 1
                    out_bytes += 6
                else:
                    out_bytes += 1
            elif cls == 7:
                if not in_num:
                    in_num = True
                    num_neg = False
                    num_acc = b - 48
                else:
                    num_acc = num_acc * 10 + (b - 48)
            elif cls == 8 and not in_num:
                in_num = True
                num_neg = True
                num_acc = 0
            else:
                if in_num:
                    val_sum += -num_acc if num_neg else num_acc
                    in_num = False
                if cls == 1:
                    in_str = True
                elif cls == 5:
                    tokens += 1
        if in_num:
            val_sum += -num_acc if num_neg else num_acc
        chk = (chk * 131 + rchk + (i & 255)) & mask56

    print(
        f"records={n} esc_needed={esc_needed} esc_seqs={esc_seqs} "
        f"tokens={tokens} out_bytes={out_bytes} val_sum={val_sum} chk={chk:014x}"
    )


if __name__ == "__main__":
    main()
