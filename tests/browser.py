"""Run real scheduler checks, then capture the simulator and lab offline."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/screenshots"
OUT.mkdir(exist_ok=True, parents=True)

with sync_playwright() as driver:
    browser = driver.chromium.launch(executable_path=os.getenv("CHROMIUM_PATH"))
    errors = []
    page = browser.new_page(viewport={"width": 1440, "height": 990})
    page.on("pageerror", lambda e: errors.append(str(e)))
    js = page.evaluate

    def open_app():
        page.goto((ROOT / "index.html").as_uri())
        js("paused=true;dirty=true")
        page.wait_for_function("document.getElementById('airport3').width > 300")

    def shot(name, setup=""):
        if setup:
            js(setup)
        js("new Promise(r => requestAnimationFrame(() => requestAnimationFrame(() => r(true))))")
        assert js("document.documentElement.scrollWidth <= innerWidth"), name
        page.screenshot(path=OUT / (name + ".png"), full_page=True, animations="disabled")

    open_app()
    shot("simulator")
    shot("night", "lightMode();camera(1,'AI202')")
    shot("rain", "lightMode();camera(0);s.weather=1;dirty=true")
    shot("map", "switchMap()")
    open_app()
    shot("guide","startLesson();nextLesson();nextLesson()")
    assert js("s.busy[0]==='AI302' && s.in[0]==='6E215' && gates()[0].id==='AI302' && s.turn===1")
    js("nextLesson();nextLesson()")
    assert js("!s.busy[0] && find('AI302').state==='parked'")
    js("nextLesson();nextLesson()")
    assert js("s.out[0]==='AI302'")
    js("nextLesson();nextLesson()")
    assert js("!find('AI302') && !gates()[0].id")
    js("nextLesson();nextLesson()")
    assert js("s.busy.includes('EM101')")
    js("nextLesson()")
    assert js("!find('EM101') && s.in[0]==='6E215'")
    js("endLesson();page(1)")
    for i,name in enumerate(['queue','priority','linked-list','stack','circular']):
        shot(name, f"selectTopic({i});moveFrame(Math.max(1,examples(topic).length-2))")
    shot("live", "liveMode=true;step()")
    shot("events","page(2)")
    open_app()
    js("insert('EM101','Delhi',1);insert('EM202','Mumbai',2);insert('EM303','Pune',2);dispatch()")
    assert js("s.urgent.join()==='EM202,EM303,EM101'")
    js("for(let i=0;i<500;i++)tick(.1)")
    assert js("!s.urgent.includes('EM202') && trail.length<=100")
    js("for(let i=0;i<33;i++)save('checkpoint')")
    assert js("historyStack.length===30")
    page.set_viewport_size({"width":390,"height":844})
    open_app()
    shot("mobile")
    shot("mobile-practice","page(1);selectTopic(1);moveFrame(2)")
    page.goto((ROOT/"lab/AeroFlow-Code-Lab.html").as_uri())
    assert js("steps.length===50")
    js("steps.forEach((_,i)=>{pos=i;show();if(document.documentElement.scrollWidth>innerWidth)throw Error('overflow '+i)})")
    assert js("steps.at(-1).after.average===15")
    page.set_viewport_size({"width":1280,"height":920})
    shot("code-lab","pos=steps.findIndex(x=>x.chapter.includes('Priority') && x.after.front==='EM202');show()")
    assert not errors, errors
    browser.close()
    print('Scheduler, guided tour, undo, practice and mobile checks passed.')
