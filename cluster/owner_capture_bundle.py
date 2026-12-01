"""Build/verify the pinned, source-only HYBRID owner capture toolkit offline."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import stat
import zipfile

SOURCE = "c51eefb73917ffda895d70aaba8485c3602ab4fb"
PINS = dict(line.split() for line in """MULTI_TX_CAPTURE.md 2bcbb74d19b48a7ea2abe05495693f5407dc247c
MULTI_TX_DIAGNOSTIC.md f047f93c63537e3acfdeae20fe9a7808703f7cad
MULTI_SERIAL_CAPTURE.md ca27fe877f920107c94200a2019f2f20cc4f9fb3
FIELD_CAMPAIGN_CAPTURE.md 39b0274724fbd5548a2d8f9070157b064b221653
SPATIAL_REJOIN_CAPTURE.md 874010ffcf15a64ccd03497211c375250cfa78a7
CHECKPOINT_REJOIN_CAPTURE.md d9c06d3324a1e482f27df9d7793f1409acbdae7e
tx_diag_capture.py be43525d0f3225dbd3afff270508e6eef7c4ac63
tx_diag_capture_test.py 6b34207d0be29b1ea5758da8c0e8796caef8ae4d
multi_serial_capture.py 4a34267d4d95bf3026c05856f86b9590b8bffc37
multi_serial_capture_test.py aad3dcd1e6d3d1dd8f2ee847f3edc86d584d96ab
field_campaign_capture.py c4c16c74abaa43b4754245cced17848beee0d300
field_campaign_capture_test.py 557299e52fec9cf5008ad6a3bb7cf55463b7b4a8
spatial_rejoin_capture.py 981e931c2ff9256af46d84f2e62a4db052c77b3d
spatial_rejoin_capture_test.py 3046ba859d9ee680eee29797333db9432bb6c172
checkpoint_rejoin_capture.py 40e3fc9f97d0b9b0af7a4ff019ca42f7a0d81cb7
checkpoint_rejoin_capture_test.py 9e9256c43de845cc60c01beb4f91769dde308e2e
transport_pair_compare.py cd59c9613235392b47ab53b729cb6b8c2f5a9055
transport_pair_compare_test.py 8193454f079b10551b26bf8af73470579ef2f25e
bench_capture.py 8ff939338ae7db916a309390e46df33f99e861e3
bench_capture_test.py 79ab53a0d7ce4cfd891453b7914cc3ceb4646f48
transport_capture.py dbba07bcfcd4b63f0314f97fc2936575fbbee988
transport_capture_test.py cef4fe49e8b4305414b41cff56ce3839e5a64246
spatial_capture.py da7581137673da5e8ba1e27a46fa28f9b8f29480
spatial_capture_test.py a96095cb3cc1b021fe3d961ab0e8023f08114623
checkpoint_capture.py 30ee10ae9a02763c3eda745146ccd635c0ed9182
checkpoint_capture_test.py 833eb4dec22f9a7478a7e2cf9d2b8864e2ce44aa""".splitlines())
LIMIT = 1024 * 1024
MANIFEST = "capture-bundle.json"


def git_blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()


def receipt(files, pins):
    if set(files) != set(pins):
        raise ValueError("payload set mismatch")
    entries = {}
    for name, data in sorted(files.items()):
        if len(data) > LIMIT or git_blob(data) != pins[name]:
            raise ValueError(f"source identity mismatch: {name}")
        entries[name] = {"git_blob": pins[name], "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}
    return (json.dumps({"schema": 1, "source_commit": SOURCE, "scope": "source-only; physical and adoption HOLD", "files": entries}, sort_keys=True, indent=2) + "\n").encode()


def verify(raw, pins=PINS):
    if len(raw) > (len(pins) + 2) * LIMIT:
        raise ValueError("archive too large")
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        infos = z.infolist()
        names = [i.filename for i in infos]
        if len(names) != len(pins) + 1 or set(names) != set(pins) | {MANIFEST}:
            raise ValueError("unexpected, duplicate or missing archive members")
        for i in infos:
            if (i.file_size > LIMIT or i.compress_type != zipfile.ZIP_STORED or i.flag_bits & 1
                    or i.is_dir() or stat.S_IFMT(i.external_attr >> 16) != stat.S_IFREG):
                raise ValueError(f"unsupported archive member: {i.filename}")
        files = {name: z.read(name) for name in pins}
        expected = receipt(files, pins)
        if z.read(MANIFEST) != expected:
            raise ValueError("manifest mismatch")
    return json.loads(expected)


def build(source, output, pins=PINS):
    files = {}
    for name in pins:
        path = source / name
        if path.is_symlink() or not path.is_file() or path.stat().st_size > LIMIT:
            raise ValueError(f"missing or unsupported source: {name}")
        with path.open("rb") as f:
            files[name] = f.read(LIMIT + 1)
    files[MANIFEST] = receipt(files, pins)
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_STORED) as z:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = (stat.S_IFREG | 0o644) << 16
            z.writestr(info, data)
    raw = buf.getvalue()
    report = verify(raw, pins)
    with output.open("xb") as f:
        f.write(raw)
    return report, hashlib.sha256(raw).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    b = sub.add_parser("build")
    b.add_argument("source", type=Path, help="raw cluster/ directory from pinned commit")
    b.add_argument("output", type=Path)
    v = sub.add_parser("verify")
    v.add_argument("archive", type=Path)
    args = p.parse_args()
    try:
        if args.command == "build":
            report, sha = build(args.source, args.output)
        else:
            with args.archive.open("rb") as f:
                raw = f.read((len(PINS) + 2) * LIMIT + 1)
            report, sha = verify(raw), hashlib.sha256(raw).hexdigest()
    except (OSError, ValueError, zipfile.BadZipFile, RuntimeError) as exc:
        p.exit(2, f"refused: {exc}\n")
    print(json.dumps({"source_commit": report["source_commit"], "files": len(report["files"]), "archive_sha256": sha, "scope": report["scope"]}, sort_keys=True))


if __name__ == "__main__":
    main()
