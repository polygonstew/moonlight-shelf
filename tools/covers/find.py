"""List Wikimedia Commons screenshots for open-source games, with license and size."""
import json, sys, time, urllib.error, urllib.parse, urllib.request

UA = {"User-Agent": "cover-art-script/1.0 (personal use)"}

def api(**params):
    params.update(format="json", action="query")
    url = "https://commons.wikimedia.org/w/api.php?" + urllib.parse.urlencode(params)
    for wait in (5, 15, 40, 90):
        time.sleep(wait)
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=30) as r:
                return json.load(r)
        except urllib.error.HTTPError as e:
            if e.code != 429:
                raise
    raise SystemExit("rate limited")

for q in sys.argv[1:]:
    data = api(generator="search", gsrsearch=f"{q} filetype:bitmap", gsrnamespace=6,
               gsrlimit=8, prop="imageinfo", iiprop="size|extmetadata|url",
               iiextmetadatafilter="LicenseShortName|Artist")
    print("==", q)
    for p in sorted(data.get("query", {}).get("pages", {}).values(), key=lambda p: p.get("index", 0)):
        ii = p["imageinfo"][0]; md = ii.get("extmetadata", {})
        lic = md.get("LicenseShortName", {}).get("value", "?")
        print(f'  {ii["width"]}x{ii["height"]}  {lic:14.14}  {p["title"]}')
