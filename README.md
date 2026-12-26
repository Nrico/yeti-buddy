# Yeti Buddy

A white desk yeti you print yourself. His face is a tiny screen, one small servo turns him, and his belly glows with his mood.

### [Meet him and install his face](https://nrico.github.io/yeti-buddy/)
In Chrome or Edge on a computer.

**Building him?** [Print the build guide](print/yeti-buddy-build-guide.pdf) (PDF, 11 pages, 6 MB). It has a drawing for every step.

<img src="images/yeti-photo.webp" width="400" alt="The printed yeti on a wooden table, white with small horns and big toes. His face is lit on the screen, his belly glows blue-violet and a white USB cable comes out between his horns."> <img src="images/yeti-real.webp" width="400" alt="The same yeti moving: he turns, looks around and blinks, and his belly changes from green to blue-violet.">

*This is the first one, printed in white PLA and working: he turns, his belly glows and he feels the desk. Printers and servos vary, so print the feet first and try the fit. If you build him, please open an issue and say how it went.*

## What he does

He blinks, looks around and turns to follow his own eyes. He has six moods, each with its own belly color: calm, happy, curious, grumpy, surprised and sleepy. After three quiet minutes he nods off.

<img src="images/yeti.webp" width="420" alt="A computer drawing of the yeti turning to one side and then the other. His eyes lead the way and his belly changes color with his mood.">

*Drawn from the print files and the face program.*

The three buttons are behind small holes above his face. Reach them with a pen tip.

| Button, from the front | Marked on the board | What it does |
|---|---|---|
| Left | 48 | Look left. Hold: less jumpy |
| Middle | 47 | Next mood, or wake up. Hold: start a lesson |
| Right | 0 | Look right. Hold: more jumpy |

### He has an inner life

<img src="images/thoughts.webp" width="560" alt="Twelve faces of the yeti looking up at a thought bubble: a snowflake, a fish, a mountain, the moon, a heart, a question mark, a steaming cup, keyboard keys, a cookie, the sun, music notes and, while he sleeps, a sheep.">

About once a minute something comes to mind. It's often what has been going on: a cup after you set one down, keys while you type, a heart after you knock. He dreams while he sleeps.

<img src="images/moments.webp" width="560" alt="Eight moments: a penguin waddles past, a snowstorm, a shooting star, the northern lights, a tiny yeti peeks in, a sneeze, a yawn and dizzy spiral eyes.">

He winks, sneezes, laughs and shivers now and then, and yawns before a nap. Tap him three times quickly and he gets dizzy. Keep going and he sulks, until you knock on the desk.

Some things are rare. They come by chance while he's awake and somebody is around, on average once in this many waking hours: a penguin 3, a snowstorm 5, a shooting star 10, the northern lights 20, his tiny cousin 60. Knock seven times and see who comes.

### He feels the desk

The board's motion sensor picks up bumps through the desk. He blinks back the number of times you knock, jumps when you tap him, glances around when a cup lands and settles in when you type. Anything strange gets a raised eyebrow. While he turns, and for about half a second after, he ignores every bump, because his own servo shakes him as hard as a knock does. If he misses a knock, wait until he's still and try again.

Every desk is different, so give him a lesson. Hold the middle button until he says **Teach me**, then follow his screen: five knocks, five cups, five taps on him and a little typing. He remembers it when unplugged. Give him a new lesson if you move him to another desk or put him in his body. A short press on the middle button stops the lesson.

He keeps only a few numbers for each kind of bump. Nothing leaves the board, and he can't tell which keys you press.

## What you need

- LOLIN S3 Mini Pro board, with no header pins soldered on ([maker's page](https://www.wemos.cc/en/latest/s3/s3_mini_pro.html))
- SG90 micro servo, with the straight two-arm horn from its bag
- About 73 g of white PLA
- Three M2 × 8 mm self-tapping screws
- Ten US nickels and strong tape, to weigh down his feet
- Thin, flexible USB-C cable, 1 m, with a straight plug no bigger than 12.4 × 7 mm
- Small zip tie or twist tie, up to 4 mm wide
- 5 V USB charger, 2 A or more
- Soldering iron, solder, wire strippers and a small Phillips screwdriver

## Print him

| File | Part |
|---|---|
| [yeti-buddy.3mf](print/yeti-buddy.3mf) | All three parts, laid out for a 256 mm bed (Bambu A1 size) |
| [feet.stl](print/feet.stl) | Feet. **Print these first** |
| [chassis.stl](print/chassis.stl) | Inner frame |
| [yeti.stl](print/yeti.stl) | Body |

Use 0.2 mm layers and no supports. The files already lie the right way up. The 3MF carries the wall and infill settings. For the STL files, use 3 walls and 15% infill for the feet, 3 walls and 30% for the frame, and 2 walls and 12% for the body.

The servo horn should press into the slot on top of the feet with almost no play. The servo should tilt into the frame past its own cable, and the board should stand on its top edge, both without force. Leave the belly unpainted, because the light shines through it.

![The feet from above and below, with the horn slot and two coin pockets, and the inner frame](images/feet-and-frame.webp)

## Give the board his face

Do this first, while the board is easy to reach.

1. Plug the board into a computer with a USB-C cable that carries data. [Open the installer](https://nrico.github.io/yeti-buddy/) in Chrome or Edge and press **Install**. It replaces whatever is on the board now.
2. Choose **USB JTAG/serial debug unit** in the list and press **Connect**.
3. Hold the board with the USB socket at the top. He should blink and look around.

These boards come with more than one kind of screen. If yours shows test cards, press any button while the card has **no red edge**. To choose again, hold the button marked 48 while you plug the board in. Only one kind of screen has been tried.

If the board isn't in the list, try another cable. Then unplug it, hold the button marked 0 while you plug it back in, let go and press Install again.

## Wire the servo

![Back of the board with the USB-C socket at the top. On the right edge, counting down from the socket: red to 5V, brown to G, 14 stays empty, orange to 13](images/servo-wiring.svg)

| Servo wire | Board pin | What it's for |
|---|---|---|
| Red | **5V** | Power, straight from the USB cable |
| Brown (sometimes black) | **G** | Ground |
| Orange (sometimes yellow or white) | **13** | Signal |

**Leave pin 14 empty.** It sits between G and 13. Don't use the 3V pin for the servo. From the front, with the USB socket at the top, the same pins are on the left edge. The pin order follows the [maker's drawing](https://www.wemos.cc/en/latest/s3/s3_mini_pro.html) for board version 1.0.0, so check it against the names printed on yours.

## Put him together

The [printable build guide](print/yeti-buddy-build-guide.pdf) shows these same steps with a drawing for each.

![The board standing on the frame with the servo behind it, the same from the back, and the finished yeti cut in half](images/inside.webp)

1. **Solder the servo to the board.** Unplug the USB cable. Cut the plug off the servo's lead, leaving about 100 mm. Push the wires up through the frame's opening from below before you solder, because the board won't fit through it later. Solder the three wires from the back and trim the ends short on the screen side.
2. **Test it.** Look for stray solder between the pins, then plug in the USB cable. The face should light up and the servo should move. Unplug it again.
3. **Screw the servo to the frame.** Tilt it and feed it up from below, cable end first, then level it. The shaft points down and sits nearest the flat front. Drive two screws up through its ears until they're snug.
4. **Stand the board on the frame.** Screen to the front, USB socket at the top, with the two tongues behind it. Fold the wires flat behind the board.
5. **Click the frame into the body.** Slide it up from below, holding the board against the frame, until both clips snap. To take him apart, press the clips in through the small round holes just above his arms.
6. **Center the servo.** Support the frame from below with your thumb. Hold the middle button through its hole while you plug the USB cable into his head, then let go. The servo stays in the middle. From now on, don't turn it by hand.
7. **Press the horn on.** Point its arms to his left and right, as near as the teeth allow. Then unplug the cable at the charger end.
8. **Screw on the feet.** Fit the slot over the horn, toes to the front, and drive one screw up through the middle. Snug is enough, because he still has to turn.
9. **Weigh down his feet.** Stack five nickels in each foot and tape over them so nothing sticks out below.
10. **Tie the cable to his tail.** Leave a loop of about 23 cm between the plug and the tail so he can turn. Lay the cable in the groove at the back and tie it through the hole beside it. Don't skip this: by calculation, even a light pull at the plug could tip him over.

Plug the charger end back in and stand him up.

| If this happens | Do this |
|---|---|
| He turns away from where his eyes look | Open a serial monitor at 115200 and type `flip`. The board remembers it. |
| He sits off center | Take the feet and horn off and repeat steps 6 to 8. |
| The screen flickers or restarts as he turns | Use a stronger charger, at least 2 A, or a better cable. |

## Change him

With [PlatformIO](https://platformio.org/install/cli) and the board plugged in:

```bash
pio run -t upload
```

| Folder | What's in it |
|---|---|
| `src/face.h` | His face, moods, colors and movement |
| `src/inner.h` | His thoughts, dreams and rare moments |
| `src/bumps.h` | How he finds, tells apart and learns bumps |
| `src/sense.h` | Reads the motion sensor |
| `src/main.cpp` | The screen, buttons, light, servo and lessons |
| `host/` | Draws every mood on a Mac, `inner.sh` draws and tests his thoughts and rare moments, and `replay.sh` tests the bump code on a recording |
| `print/` | Print files |
| `design/` | The 3D model's source, in the Partdown format used by Claude's 3D Builds |
| `installer/` | The page's source. `python3 installer/build.py --compile` rebuilds `docs/` |

<details>
<summary>Commands over USB</summary>

Open a serial monitor at 115200 and type `mood 0` to `mood 5`, `think cup` or any other picture, `act penguin` or any other moment (the names are in `src/inner.h`), `turn -40` to `turn 40`, `center` to hold the servo in the middle, `go` to let him move again, `flip` to reverse the servo, or `panel choose` to pick the screen kind again.

For bumps: `learn` starts a lesson, `forget` erases it, `jumpy 1` to `jumpy 5` sets how easily he notices, `feel` prints every bump, and `hear knock 3`, `hear cup`, `hear tap`, `hear typing` or `hear odd` shows a reaction.

</details>

## License

The code, model and print files are under the [MIT license](LICENSE). Other people's open-source work is listed in [THIRD-PARTY.md](THIRD-PARTY.md). This is a hobby project and isn't connected with WEMOS or LOLIN.
