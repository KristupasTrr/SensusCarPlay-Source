# The map on the driver display

What the iPhone shows between the gauges can be chosen in the app: how much of the map, how large the directions, and which of them.

| As it comes | An example: small directions at the top, map further away |
| --- | --- |
| <img src="driver-display-settings.png" width="380" alt="Settings, Driver display, with nothing changed"> | <img src="driver-display-chosen.png" width="380" alt="Settings, Driver display: directions at the top, 800 x 600, five steps further away, no arrival time"> |

1. Open the settings: with the gear at the top right, or, while CarPlay is on, with the **SensusCarPlay** icon on its home screen.
2. Open **Driver display** and choose. Each choice is kept at once, and **Clear data** leaves it alone. With the iPhone connected the map follows at once.
3. **Resolution** and **Under map** are greyed out while the iPhone is connected: both are settled when it connects. Disconnect it, choose, and connect it again.

| With the iPhone connected | Arrival time under the map |
| --- | --- |
| <img src="driver-display-connected.png" width="380" alt="Settings, Driver display, with the iPhone connected: Resolution and Under map are greyed out"> | <img src="driver-display-under.png" width="380" alt="Settings, Driver display: Arrival time, Under map is chosen"> |

[All the settings of the app](settings.md)

## The settings

| Setting | What it does |
| --- | --- |
| **Show** | **Map + directions**: the map with the next turn. **Map only**: no directions. **Directions**: the next turn without a map. |
| **Position of directions** | Where the next turn stands on the map: **Left**, **Right** or **Top**. **Auto** leaves it to the iPhone. Only with **Map + directions**. |
| **Resolution** | How large the picture is that the iPhone draws. **640 × 480** is the size of the display itself and the sharpest. With **720 × 540** and **800 × 600** the app makes the picture smaller to fit: directions and letters shrink by 11% and 20%, and more of the map is seen. Small letters get a little less sharp, and the radio has more to do. |
| **Map zoom** | **−** shows more of the surroundings, **+** goes closer, up to five steps each way. The steps follow about six seconds after the map appears, one after the other; changed later, they follow at once. |
| **Arrival time** | **Off**: not shown. **On map**, the default: the iPhone draws it on the map. **Under map**: it stands under the map with the distance still to go, the next turn with its arrow, and the street. That strip covers the lower edge of the map. Only while the iPhone leads the way, and only with Apple Maps or Google Maps. |
| **Speed limit sign** | Whether the map shows the sign with the speed limit. **Auto**, the default: as it is set in the iPhone. **On** and **Off** ask for it or against it. The iPhone's navigation app draws it, so it depends on the app, the country and the road, and it may only be there while a route is followed. |
| **Song under the map** | **On change**, the default: the car's own short notice of a new song. **Off**: no songs on the driver display, also not with its map turned off. It changes at once; after the car has started it can take some ten seconds. |

To go back to how it was: **Map + directions**, **Auto**, **640 × 480**, **Standard**, arrival time on the map, speed limit sign on auto, song under the map on change.

## The driver display only

**Settings > General > Driver display only** keeps CarPlay off the centre screen; the map and the sound go on. It is off as shipped. To see CarPlay there all the same, open the app and tap **Show CarPlay here**, or choose **Apple CarPlay** on the driver display. It stays allowed until the iPhone has been gone for ten seconds.

The app has to stay open, as it plays the sound: leave it with the Home button. With **Start with the car** on, it may still come up when the iPhone connects, if it was not open, but not on the full screen.

## Which navigation app follows what

The iPhone draws all of this, and the app can only ask for it.

| | Resolution | Map zoom | Show, position, arrival time on the map | Arrival time under the map |
| --- | --- | --- | --- | --- |
| Apple Maps | yes | yes | yes | yes |
| Google Maps | yes | yes | decides for itself, may ignore them | yes |
| Waze | yes | no | decides for itself, may ignore them | no |

The iPhone does not say how far the map is zoomed, so the app counts its steps from the iPhone's own standard at each connection.

The place on the driver display cannot get larger: the radio only has a surface of 640 × 480 there, of which the gauges leave about 464 × 380 free.
