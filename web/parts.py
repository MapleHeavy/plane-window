# Shared pieces for the private page and the public site.
CSS='''
:root{color-scheme:light dark;--wall:light-dark(#d3d5d6,#23272e);--ink:light-dark(#1b1f25,#eceef0);--mute:light-dark(#454c55,#a9b0b9);--key:light-dark(#e8e9e9,#323841);--edge:light-dark(#b3b7ba,#454c57);--on:#f2c230}
:root[data-theme=light]{color-scheme:light}:root[data-theme=dark]{color-scheme:dark}
*{box-sizing:border-box;min-width:0}html{scroll-padding-top:12px;scroll-behavior:smooth}
body{margin:0;background:var(--wall);color:var(--ink);font:17px/1.55 Barlow,system-ui,sans-serif;overflow-x:clip}
@media (prefers-reduced-motion:reduce){html{scroll-behavior:auto}*,*::before,*::after{animation:none!important;transition:none!important}}
h1,h2,h3,button,.big{font-family:"Barlow Condensed",system-ui,sans-serif}h1{font-weight:600;font-size:clamp(38px,6vw,56px);line-height:1.02;margin:0 0 12px}h2{font-weight:600;font-size:20px;line-height:1.2;margin:22px 0 8px}h3{font-weight:600;font-size:18px;line-height:1.2;margin:16px 0 8px}
p{margin:0 0 12px;max-width:62ch}.m{color:var(--mute);font-size:15px}b{font-weight:500}a{color:inherit;text-underline-offset:3px}
main{overflow-x:clip;max-width:1080px;margin:auto;padding:0 16px 40px;display:grid;grid-template-columns:500px minmax(0,1fr);gap:0 48px;align-items:start}
.intro{grid-column:2;padding-top:16px}#win{grid-column:1;grid-row:1/span 2}.ctl{grid-column:2}
@media(max-width:860px){main{grid-template-columns:minmax(0,1fr)}.intro,.ctl,#win{grid-column:1;grid-row:auto}.intro{padding-top:4px}}
/* The printed case, drawn to size from the print files at 0.198 mm a pixel: body 106 x 166 mm, slim ring, new stand. */
#win{--s:.8;position:relative;width:calc(535px*var(--s));height:calc(878px*var(--s));justify-self:center;margin:12px 0}
@media(min-width:861px){#win{position:sticky;top:12px}}@media(min-width:861px) and (min-height:860px){#win{--s:.93}}@media(min-width:861px) and (max-height:740px){#win{--s:.72}}
/* on a phone it's cropped in close: the sides run off the screen so the picture can be bigger */
@media(max-width:500px){#win{--s:.88;margin:14px 0 4px}}@media(max-width:380px){#win{--s:.76}}
.case{position:absolute;left:0;top:0;width:535px;height:878px;scale:var(--s);transform:translate(50%,50%) perspective(1500px) rotateX(var(--rx,0deg)) rotateY(var(--ry,0deg)) translate(-50%,-50%);transform-origin:0 0;transition:transform .25s ease-out}
.case i{position:absolute;display:block}
.body{inset:0 0 40px;border-radius:81px;background:linear-gradient(160deg,#efece4,#e2dfd5 45%,#d3cfc4);box-shadow:inset 3px 3px 5px #fbf9f4,inset -4px -5px 9px #b4afa3,0 26px 40px -12px rgba(0,0,0,.38)}
.ring{left:61.5px;top:81px;width:412px;height:616px;border-radius:150px;background:linear-gradient(165deg,#a2a4a7,#8b8d91 40%,#75777b);box-shadow:inset 3px 4px 5px #c3c5c8,inset -4px -5px 8px #5b5d61,0 5px 9px rgba(70,64,52,.42)}
.lip{left:128px;top:146px;width:279px;height:486px;border-radius:84px;background:linear-gradient(#4f5155,#7e8084 60%,#a5a7aa)}
.stand{left:25px;top:747px;width:485px;height:131px;border-radius:14px 14px 10px 10px;background:linear-gradient(90deg,rgba(0,0,0,.35),transparent 7% 93%,rgba(0,0,0,.35)),linear-gradient(#5d6066,#45484d 15px,#2c2e32 17px,#303236 60%,#1f2023);box-shadow:inset 0 1px 1px #83868c,0 -6px 9px -3px rgba(60,54,42,.45),0 22px 26px -10px rgba(0,0,0,.5)}
#glass{position:absolute;left:116.5px;top:134px;width:302px;height:510px;background:#050607}
#glass canvas{position:absolute;left:15px;top:15px;width:272px;height:480px;touch-action:pan-y;cursor:grab}
#off{position:absolute;inset:0;background:#030303;border:0;padding:0;cursor:pointer;opacity:0;pointer-events:none;transition:opacity .9s}#off.on{opacity:1;pointer-events:auto}
.k{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.k button,.btn{min-height:44px;padding:0 14px;border:1px solid var(--edge);border-radius:6px;background:var(--key);color:var(--ink);font:500 18px "Barlow Condensed",sans-serif;cursor:pointer;display:inline-flex;align-items:center;text-decoration:none}
.k button[aria-pressed=true],.btn.y{background:var(--on);border-color:var(--on);color:#1b1f25}
input,select{height:44px;max-width:100%;font:500 18px "Barlow Condensed",sans-serif;padding:0 10px;border:1px solid var(--edge);border-radius:6px;background:var(--key);color:var(--ink)}#tcode,#tcity,#big,#line{text-transform:uppercase}
:focus-visible{outline:3px solid var(--on);outline-offset:2px}.how{margin:0 0 12px;padding-left:1.1em}.how li{margin:4px 0}
details{border-top:1px solid color-mix(in srgb,currentColor 24%,transparent)}details:last-of-type{border-bottom:1px solid color-mix(in srgb,currentColor 24%,transparent)}
summary{min-height:52px;padding:8px 0;display:flex;align-items:center;justify-content:space-between;gap:16px;cursor:pointer;font:600 20px/1.2 "Barlow Condensed",sans-serif;list-style:none}summary::-webkit-details-marker{display:none}summary::after{content:"";flex:none;width:9px;height:9px;margin-right:4px;border:solid;border-width:0 2px 2px 0;transform:rotate(45deg);transition:transform .18s ease-out}details[open]>summary::after{transform:rotate(225deg)}summary:hover{text-decoration:underline;text-underline-offset:4px}
details>.x{padding:0 0 22px}.folds{margin:20px 0 14px}h1,h2{text-wrap:balance}.x>:first-child{margin-top:0}
#phone .k+.k{margin-top:8px}#phone button{background:var(--ink);color:var(--wall);border-color:var(--ink)}
.lb label{display:block!important}.lb .btn{min-width:0}#lb{max-width:460px}label{display:inline-flex;align-items:center;gap:8px;flex-wrap:wrap}
'''
FONT='<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow+Condensed:wght@500;600&family=Barlow:wght@400;500&display=swap">'
WIN='''<div id="win"><div class="case"><i class="body"></i><i class="ring"></i><i class="lip"></i>
<div id="glass"><canvas id="c" width="272" height="480" role="img" aria-label="A 3D plane flying above a split-flap board with its route and details"></canvas><button id="off" type="button" tabindex="-1" aria-label="Asleep. Tap to wake"></button></div><i class="stand"></i></div></div>'''
CTRL='''<p id="st" class="m" role="status"></p>
<h2>Try it</h2><p>Swipe the board to change modes, tap the plane for a close-up, or pull the shade down.</p><div class="k" id="b"></div>
<div class="folds"><details name="demo"><summary>Send a plane over</summary><div class="x"><div class="k" id="f"></div></div></details>
<details name="demo"><summary>Rare, famous and faraway planes</summary><div class="x"><h3>Passing high overhead</h3><div class="k" id="fo"></div>
<h3>Famous planes</h3><div class="k" id="fm"></div><p class="m" style="margin-top:6px">Blue rim is famous, red is rare, gold is one you've flown on. Santa only flies on Christmas Eve, but you can meet him early here. Nomadic, the ferry pilots, get the full rainbow.</p>
<h3>When something's up</h3><div class="k" id="cx"></div><p class="m" style="margin-top:6px">Emergencies jump the queue and turn the rim red. A type you've never seen goes green and gets a number on your life list.</p>
<h3>Every model</h3><div class="k"><select id="any" aria-label="Pick any aircraft type"></select></div>
<h3>Planes you've been on</h3><div class="k"><select id="m" aria-label="Pick a plane you've flown on"></select></div><p class="m" style="margin-top:6px">@@MINENOTE@@</p></div></details>
<details name="demo"><summary>Weather and time of day</summary><div class="x"><div class="k" id="h"></div><div class="k" id="wx" style="margin-top:8px"></div><div class="k" id="mo" style="margin-top:8px"></div><p class="m" style="margin-top:6px">Tonight's moon is the real one: today's phase, about where it is over Toronto. If it hasn't come up at the time you picked, it isn't there. Storms have lightning.</p></div></details>
<details name="demo"><summary>Everything you can tap</summary><div class="x"><ul class="how"><li><b>Swipe the board</b> to change modes.</li><li><b>Tap the board</b> for a plain list of what's up there.</li><li><b>In the logbook</b>, tap a tab to change sections, a heading to sort (again to flip it), and the left or right side to turn the page. The last tab is a map.</li><li><b>Tap the plane</b> for a close-up. Drag to spin it.</li><li><b>Pull the shade down</b> from the top to put it to sleep.</li><li><b>Tap anywhere</b> to wake it back up.</li></ul></div></details>
<details name="demo"><summary>Pilot talk</summary><div class="x"><div class="k" id="pl"></div><p class="m" style="margin-top:6px">Pilot mode has flight levels, Mach numbers and what controllers really call each airline. Try it on the British A350.</p></div></details>
<details name="demo"><summary>Settings, like on your phone</summary><div class="x"><div id="phone"><p class="m">On the real one you open planewindow.local on the same Wi-Fi. These work here too.</p>
<form id="t"><h3>Next flight</h3><div class="k"><input id="tflight" maxlength="8" aria-label="Flight number" placeholder="AC856" style="width:6em"><input id="tdate" type="date" aria-label="Date"><input id="ttime" type="time" aria-label="Time, optional"></div><p class="m" style="margin:6px 0 8px">Type a flight number and date. The time is optional: without it, it counts days. The airport and city fill themselves in.</p><div class="k"><input id="tcode" maxlength="3" aria-label="Airport code" style="width:4.5em"><input id="tcity" maxlength="14" aria-label="City" style="width:9.5em"></div><div class="k"><button>Save and count down</button><button type="button" id="tland">Pretend it landed</button></div></form><form id="k"><h3>Track a flight</h3><div class="k"><input id="kwho" maxlength="14" aria-label="Who is on it" style="width:9.5em"><input id="kflight" maxlength="9" aria-label="Flight number" style="width:6em"></div><p class="m" style="margin:6px 0 8px">See how far someone has left and about when they land.</p><div class="k"><button>Track it</button></div></form>
<form id="s"><h3>Your sign</h3><div class="k"><input id="big" maxlength="7" aria-label="Big line, 7 letters" style="width:7em"><input id="line" maxlength="14" aria-label="Small line, 14 letters" style="width:10em"></div><div class="k"><button>Save and show</button></div></form>
<form id="z"><h3>Sleep hours</h3><div class="k"><label>Off at <input id="zfrom" type="time"></label><label>On at <input id="zto" type="time"></label><label>A tap wakes it for <select id="zwake"><option value="1">1 minute</option><option value="2">2 minutes</option><option value="5">5 minutes</option><option value="15">15 minutes</option></select></label></div><div class="k"><button>Try sleep now</button></div></form></div></div></details>
<details name="demo"><summary>Your logbook</summary><div class="x"><p class="m">On the real one this is on the same settings page. @@LOGNOTE@@</p><div id="lb"></div></div></details>
<details name="demo"><summary>Speed</summary><div class="x"><div class="k" id="sp"></div><p class="m" style="margin-top:6px" id="spn"></p></div></details>
</div>
<p class="m">Planes here are samples, not live, with made-up tail numbers, ages and counts apart from the famous ones. The picture is drawn by the same code the screen runs, at its real 272 x 480 pixels. Airline paint is our own take, with no logos.</p>'''
FPS=[19,14]
