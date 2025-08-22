
# ── CONFIG ──────────────────────────────────────────────────────────────────────
SIGFOX_URL = (
    "https://backend.sigfox.com/device/1950910/csv/device-messages/"
    "global-export.csv?fields=ackRequired&fields=getComputedLocationExportCsv.radius&"
    "fields=getComputedLocationExportCsv.lng&fields=getComputedLocationExportCsv.lat&"
    "fields=getComputedLocationExportCsv.getSource&fields=getCsvGroupIdForExportableCountry&"
    "fields=getRawString&fields=did&fields=getDownlinkAnswerStatus.data&"
    "fields=getClientAnswerStatus&fields=getQualityRepeaters&fields=getCsvGroupIdForExportableName&"
    "fields=getGroundInfos.getRssi2Display&fields=getGroundInfos.napmId&"
    "fields=getGroundInfos.getHexId&fields=getGroundInfos.getRssiRepeaters2Display&"
    "fields=getGroundInfos.getDelay&fields=rolloverCounter&fields=seqNumber&fields=time&"
    "fromTime=&toTime=&deviceId=1DC4BE&since=1745257402000&fullPage=pg%3D1&page=1&pg=1&"
)

COOKIES = {  # paste from your browser; refresh before they expire
    '_cfuvid': 'fXn3XzE_4weP5ppqaWfK5W3749OMUEBNIEsV3bjvH3w-1744964014366-0.0.1.1-604800000',
    'SIGFOX_DEVICE_FINGERPRINT': 'dc474d51-b22a-4a4e-9e4c-f731a0aeb30a',
    'SIGFOX_SESSION_PORTAL': 'OjY4MDQwNmYzZDM4NjNjNDExMGE3MzNhZQ==',
    'JSESSIONID': 'node0d2kkztfitlcl5cg8k0f9kdkg562.node0',
    'mp_7d9a35909d0487b20c15b52b6b7b9d29_mixpanel': '%7B%22distinct_id%22%3A%20%221964477874b7b9-0f2633308ecab6-1a525636-13c680-1964477874c2240%22%2C%22%24search_engine%22%3A%20%22google%22%2C%22%24initial_referrer%22%3A%20%22https%3A%2F%2Fwww.google.com%2F%22%2C%22%24initial_referring_domain%22%3A%20%22www.google.com%22%7D',
    'cf_clearance': 'o5idhfo4DSAjn_1VxWKkbUM3uXeQ5vB276UI0XJRizM-1745251696-1.2.1.1-G7BOQ9XBBmr_CW27IT6q3Rzg4rDbRTdz1QIXyqAn9DmQxM3xz_ChF..oF.v0nCXQIXJjpm3DGNaBlWLAgE9mO8jeBjHxZIfFgSh4txWbiIuAqqsAuAtqwyD_99VH2HQyuS3vLLGyw57faRo7fVGJsCzHagP6_lIkFdPbNMEP9qp1kcdevQvPmD9JhFRc6HuxDbmbifc6CoAC0cvQTEgxCD2hGG4purB_vazsp7lJrjtZTrhEp2NOSfQ2ntXkXoy6IHdjZxGArPO7GK4TVQc6_ydlHyIge1G11uC8818UdU1GHBG71cLvvssOWErfuGioxBgTiivRY_Pt1qGSyw5zp0x3r6QhLe7zh1qVf._XVt0',
    'SPRING_SECURITY_REMEMBER_ME_COOKIE_PORTAL': 'am9uaTIxYW0lNDBzdHVkZW50LmNicy5kazoxNzQ1MzM5OTU1MjI0OjE2OGFjZDEwOTc3NDc1ZWU1MmRhMTA2YjZhODZlNDhm',
    'mp_9806be1b965a3e27891fb7a4425aa657_mixpanel': '%7B%22distinct_id%22%3A%20%2219647f671644f0-02ae8292f32893-1a525636-1fa400-19647f671652667%22%2C%22%24search_engine%22%3A%20%22google%22%2C%22%24initial_referrer%22%3A%20%22https%3A%2F%2Fwww.google.com%2F%22%2C%22%24initial_referring_domain%22%3A%20%22www.google.com%22%2C%22__alias%22%3A%20%22680209ebf6b691304e63833e%22%2C%22__mps%22%3A%20%7B%7D%2C%22__mpso%22%3A%20%7B%7D%2C%22__mpa%22%3A%20%7B%7D%2C%22__mpu%22%3A%20%7B%7D%2C%22__mpap%22%3A%20%5B%5D%7D',
    '__cf_bm': 'OVjiS1TlK6uUrkiAY_qX93t4LV.BclhzZ1PYVCNCKYI-1745259301-1.0.1.1-73rurddIttafrM6JTMkBP3t7SnsaSk18zn7cJ.8Q9wgVp1e6UIYJrJODkEECy9PGZIUOgbdVhzlt9_iOhmXh40vRFG8vyXMCDZ77AbNI5H8',
}

HEADERS = {
    'accept': 'text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,image/apng,*/*;q=0.8,application/signed-exchange;v=b3;q=0.7',
    'accept-language': 'en-US,en;q=0.9,da;q=0.8',
    'priority': 'u=0, i',
    'referer': 'https://backend.sigfox.com/device/1950910/messages',
    'sec-ch-ua': '"Google Chrome";v="135", "Not-A.Brand";v="8", "Chromium";v="135"',
    'sec-ch-ua-mobile': '?0',
    'sec-ch-ua-platform': '"macOS"',
    'sec-fetch-dest': 'document',
    'sec-fetch-mode': 'navigate',
    'sec-fetch-site': 'same-origin',
    'sec-fetch-user': '?1',
    'upgrade-insecure-requests': '1',
    'user-agent': 'Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/135.0.0.0 Safari/537.36',
    # 'cookie': '_cfuvid=fXn3XzE_4weP5ppqaWfK5W3749OMUEBNIEsV3bjvH3w-1744964014366-0.0.1.1-604800000; SIGFOX_DEVICE_FINGERPRINT=dc474d51-b22a-4a4e-9e4c-f731a0aeb30a; SIGFOX_SESSION_PORTAL=OjY4MDQwNmYzZDM4NjNjNDExMGE3MzNhZQ==; JSESSIONID=node0d2kkztfitlcl5cg8k0f9kdkg562.node0; mp_7d9a35909d0487b20c15b52b6b7b9d29_mixpanel=%7B%22distinct_id%22%3A%20%221964477874b7b9-0f2633308ecab6-1a525636-13c680-1964477874c2240%22%2C%22%24search_engine%22%3A%20%22google%22%2C%22%24initial_referrer%22%3A%20%22https%3A%2F%2Fwww.google.com%2F%22%2C%22%24initial_referring_domain%22%3A%20%22www.google.com%22%7D; cf_clearance=o5idhfo4DSAjn_1VxWKkbUM3uXeQ5vB276UI0XJRizM-1745251696-1.2.1.1-G7BOQ9XBBmr_CW27IT6q3Rzg4rDbRTdz1QIXyqAn9DmQxM3xz_ChF..oF.v0nCXQIXJjpm3DGNaBlWLAgE9mO8jeBjHxZIfFgSh4txWbiIuAqqsAuAtqwyD_99VH2HQyuS3vLLGyw57faRo7fVGJsCzHagP6_lIkFdPbNMEP9qp1kcdevQvPmD9JhFRc6HuxDbmbifc6CoAC0cvQTEgxCD2hGG4purB_vazsp7lJrjtZTrhEp2NOSfQ2ntXkXoy6IHdjZxGArPO7GK4TVQc6_ydlHyIge1G11uC8818UdU1GHBG71cLvvssOWErfuGioxBgTiivRY_Pt1qGSyw5zp0x3r6QhLe7zh1qVf._XVt0; SPRING_SECURITY_REMEMBER_ME_COOKIE_PORTAL=am9uaTIxYW0lNDBzdHVkZW50LmNicy5kazoxNzQ1MzM5OTU1MjI0OjE2OGFjZDEwOTc3NDc1ZWU1MmRhMTA2YjZhODZlNDhm; mp_9806be1b965a3e27891fb7a4425aa657_mixpanel=%7B%22distinct_id%22%3A%20%2219647f671644f0-02ae8292f32893-1a525636-1fa400-19647f671652667%22%2C%22%24search_engine%22%3A%20%22google%22%2C%22%24initial_referrer%22%3A%20%22https%3A%2F%2Fwww.google.com%2F%22%2C%22%24initial_referring_domain%22%3A%20%22www.google.com%22%2C%22__alias%22%3A%20%22680209ebf6b691304e63833e%22%2C%22__mps%22%3A%20%7B%7D%2C%22__mpso%22%3A%20%7B%7D%2C%22__mpa%22%3A%20%7B%7D%2C%22__mpu%22%3A%20%7B%7D%2C%22__mpap%22%3A%20%5B%5D%7D; __cf_bm=OVjiS1TlK6uUrkiAY_qX93t4LV.BclhzZ1PYVCNCKYI-1745259301-1.0.1.1-73rurddIttafrM6JTMkBP3t7SnsaSk18zn7cJ.8Q9wgVp1e6UIYJrJODkEECy9PGZIUOgbdVhzlt9_iOhmXh40vRFG8vyXMCDZ77AbNI5H8',

}

#!/usr/bin/env python3
"""
Sigfox CSV → Elasticsearch geodata ingest
with verbose debugging.
"""
import io
import time
import csv
import requests
from datetime import timezone
from dateutil import parser, tz
from elasticsearch import Elasticsearch, helpers

ES_HOST     = "http://localhost:9200"
INDEX       = "sigfox-mqtt-geodata"
POLL_SECONDS = 15
DEBUG        = True          # ← turn off once everything works
# ────────────────────────────────────────────────────────────────────────────────

es = Elasticsearch(ES_HOST)

# ── helpers ────────────────────────────────────────────────────────────────────
def ensure_index():
    if es.indices.exists(index=INDEX):
        return
    es.indices.create(
        index=INDEX,
        mappings={
            "properties": {
                "@timestamp": {"type": "date"},
                "geo": {"properties": {"location": {"type": "geo_point"}}}
            }
        },
    )
    print(f"[+] Created index '{INDEX}'")

def sign_extend_24(v: int) -> int:
    return v | 0xFF000000 if v & 0x800000 else v

def decode_payload(hexstr: str):
    b = bytes.fromhex(hexstr)
    if len(b) != 9:
        raise ValueError("payload must be 9 bytes, got %d" % len(b))
    lat_raw = sign_extend_24(int.from_bytes(b[0:3], "big"))
    lon_raw = sign_extend_24(int.from_bytes(b[3:6], "big"))
    alt_raw = int.from_bytes(b[6:8], "big")
    spd_raw = b[8]
    return lat_raw / 1e4, lon_raw / 1e4, float(alt_raw), float(spd_raw)

def sniff_dialect(first_kb: str):
    """Let csv.Sniffer figure out the delimiter; default to tab."""
    try:
        return csv.Sniffer().sniff(first_kb, delimiters="\t,;")
    except csv.Error:
        return csv.get_dialect("excel-tab")

def normalise_key(key: str) -> str:
    return key.strip().lower().replace(" ", " ")  # NB: replace unicode NBSP

def find_column(rowkeys, wanted):
    """Return the actual column name that matches `wanted`
    (case/space‑insensitive)."""
    wanted = wanted.lower()
    for k in rowkeys:
        if normalise_key(k) == wanted:
            return k
    return None

def parse_csv(text):
    sample = text[:1024]
    dialect = sniff_dialect(sample)
    if DEBUG:
        delim = repr(dialect.delimiter)
        print(f"[debug] csv.Sniffer chose delimiter {delim}")

    reader = csv.DictReader(io.StringIO(text), dialect=dialect)
    fieldnames = reader.fieldnames or []
    if DEBUG:
        print("[debug] header fields →", fieldnames)

    # figure out the real column labels
    col_data      = find_column(fieldnames, "data")
    col_ts        = find_column(fieldnames, "timestamp")
    col_seq       = find_column(fieldnames, "sequence number")
    col_rollover  = find_column(fieldnames, "rollover counter")
    col_did       = find_column(fieldnames, "device id")

    if not all([col_data, col_ts]):
        raise RuntimeError("Could not locate 'Data' and/or 'Timestamp' columns")

    for idx, row in enumerate(reader):
        if DEBUG and idx == 0:
            print("[debug] first row →", row)

        payload = row.get(col_data, "").strip()
        if not payload:
            continue

        lat, lon, alt, spd = decode_payload(payload)

        # Timestamp conversion
        local_dt = parser.parse(row[col_ts]).replace(
            tzinfo=tz.gettz("Europe/Copenhagen")
        )
        utc_dt = local_dt.astimezone(timezone.utc)

        seq = row.get(col_seq, "").strip()
        rollover = row.get(col_rollover, "").strip()
        doc_id = f"{rollover}_{seq}" if seq else None

        yield {
            "_id": doc_id,
            "_index": INDEX,
            "_source": {
                "@timestamp": utc_dt.isoformat(),
                "lat": lat,
                "lon": lon,
                "alt": alt,
                "spd": spd,
                "geo": {"location": f"{lat},{lon}"},
                "seqNumber": int(seq) if seq else None,
                "rolloverCounter": int(rollover) if rollover else None,
                "payload": payload,
                "deviceId": row.get(col_did, "").strip(),
            },
        }

def fetch_latest():
    r = requests.get(SIGFOX_URL, cookies=COOKIES, headers=HEADERS, timeout=20)
    if DEBUG:
        print("req -> ", r, "| Content‑Type:", r.headers.get("Content-Type"))
        print("[debug] first 200 bytes ↓\n", r.text[:200].replace("\n","⏎"))
    r.raise_for_status()
    return r.text

# ── main loop ──────────────────────────────────────────────────────────────────
def main():
    ensure_index()
    print(f"[*] Polling Sigfox every {POLL_SECONDS}s – ctrl‑c to stop")
    while True:
        try:
            csv_text = fetch_latest()
            docs = list(parse_csv(csv_text))
            if docs:
                helpers.bulk(es, docs, raise_on_error=False, refresh=False)
                print(f"[+] Indexed {len(docs)} docs @ {time.strftime('%X')}")
            else:
                print("[-] No new data")
        except Exception as exc:
            print(f"[!] Error: {exc}")
        time.sleep(POLL_SECONDS)

if __name__ == "__main__":
    main()
