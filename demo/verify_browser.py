"""Optional browser QA. Installs nothing and serves only a built demo on loopback.
pip install playwright; playwright install chromium
python demo/verify_browser.py --site build/web --screens docs/screenshots
"""
import argparse,functools,http.server,pathlib,threading
from playwright.sync_api import sync_playwright

p=argparse.ArgumentParser();p.add_argument("--site",type=pathlib.Path,required=True);p.add_argument("--screens",type=pathlib.Path,required=True);p.add_argument("--chromium");a=p.parse_args()
a.screens.mkdir(parents=True,exist_ok=True)
class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self,*args):pass
handler=functools.partial(Quiet,directory=str(a.site.resolve()))
server=http.server.ThreadingHTTPServer(("127.0.0.1",0),handler)
threading.Thread(target=server.serve_forever,daemon=True).start()
url=f"http://127.0.0.1:{server.server_port}/"
try:
  with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=a.chromium,args=["--use-gl=angle","--use-angle=swiftshader","--enable-unsafe-swiftshader","--no-sandbox","--disable-dev-shm-usage"])
    page=b.new_page(viewport={"width":960,"height":600},device_scale_factor=1);errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("console",lambda msg:errors.append(msg.text) if msg.type=="error" else None)
    page.goto(url)
    def phase(value):page.wait_for_selector(f'canvas[data-phase="{value}"]',timeout=6000)
    def click_secret():
      xy=list(map(float,page.locator("canvas").get_attribute("data-spoiler-bounds").split(",")))
      page.mouse.click(xy[0]+9,xy[1]+8)
    phase("hidden");page.screenshot(path=str(a.screens/"01-hidden.png"))
    # At this viewport the slow-motion checkbox is immediately after Hide again.
    page.mouse.click(208,469);click_secret();phase("revealing");page.wait_for_timeout(420)
    assert page.locator("canvas").get_attribute("data-phase")=="revealing"
    page.screenshot(path=str(a.screens/"02-revealing.png"));phase("revealed")
    page.screenshot(path=str(a.screens/"03-revealed.png"))
    page.mouse.click(118,469);phase("hidden")
    page.mouse.click(360,469)
    page.evaluate("""window.seen=[]; const c=document.querySelector('canvas'); new MutationObserver(()=>{let p=c.dataset.phase;if(window.seen.at(-1)!==p)window.seen.push(p)}).observe(c,{attributes:true,attributeFilter:['data-phase']});""")
    click_secret();phase("revealed")
    assert "revealing" not in page.evaluate("window.seen"),"Reduced motion unexpectedly animated"
    page.reload();phase("hidden");page.keyboard.press("Tab");page.keyboard.press("Enter");phase("revealed")
    page.set_viewport_size({"width":390,"height":700});page.reload();phase("hidden");click_secret();phase("revealed")
    assert not errors,errors
    print(f"{b.version}: three uncropped screenshots, pointer ripple, reset, reduced-motion control, keyboard Enter, and narrow viewport passed")
    b.close()
finally:server.shutdown()
