# Build yourself

This guide is for developers working with the original Unreal project. [Install the compiled game](../README.md#install-on-windows)

## Package a Windows release

Run the [Windows release builder](https://github.com/david-higgsfield/palm-heat/releases/download/v1.0.1/Palm-Heat-Windows-Builder.exe) beside the original `Game` folder. The build PC needs Unreal Engine 5.8 and about 100 GB free. The builder checks the Microsoft C++ tools and Windows SDK and creates the player package in `1.0.1\Installer`.

[Download the developer ZIP with the English guide](https://github.com/david-higgsfield/palm-heat/releases/download/v1.0.1/Palm-Heat-Windows-Builder.zip)

## Run in Unreal Editor

1. Install Unreal Engine 5.8 with its C++ build tools.
2. Open `GulfPrototype.uproject` and build the `GulfPrototypeEditor` target in Development. The editor opens the Miami map by default.
3. To play the Beach City scene with the daytime lighting, traffic, police and destructible hotel, run this command from the project directory in a POSIX shell with `UnrealEditor` on your path.

```sh
UnrealEditor "$PWD/GulfPrototype.uproject" /Game/CityBeachStrip/Maps/CityBeachStrip -game -culture=en \
  -PalmNight=1 -PalmLookPreset=RefDay -PalmClipHud=0 -PalmClipNoMap=0 \
  "-ExecCmds=r.Streaming.PoolSize 3072" \
  -PalmStartPreset=now -PalmOursHero=3 -PalmOursWardrobe=S60 -PalmOursCast=1 \
  -PalmOursPaint=A -PalmOursNames=1 -PalmOursSigns=1 -PalmOursShapes=1 -PalmOursFar=1 \
  -PalmTrafficPaces=1 -PalmTrafficCount=80 -PalmTrafficCap=80 -PalmTrafficTurns=2 \
  -PalmBeachLoops=1 -PalmBeachBothWays=1 -PalmBoardNew=b -PalmBoardView=23 \
  -PalmClipBlock=1 -PalmClipPolice=1 -PalmClipPoliceGlow=0.45 \
  -PalmClipPoliceLight=0.08 -PalmClipPoliceHead=0.25 \
  -PalmPoliceSwatHoldMin=750 -PalmPoliceSwatHoldMax=1350 -PalmPoliceSwatBrake=1400 \
  -PalmPoliceSwatMotor=1800 -PalmPoliceSwatTop=3600 -PalmPoliceSwatStand=2100 \
  -PalmHotelNew=1 -PalmHotelNewCollapse=1 -PalmHotelLobby=1 -PalmCarWreck=1 -PalmCarGrenade=1
```

`-PalmNight=1` loads the lighting level on which the `RefDay` preset builds the daylight scene.
