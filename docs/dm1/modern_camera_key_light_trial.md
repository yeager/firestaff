# Modern camera key light trial

`FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT=1` rotates the Modern directional
light with the party camera. Its horizontal direction is 0.56 units toward
the camera and 0.35 units toward camera left; the existing vertical direction,
intensity, material BRDF, atmosphere, and source silhouettes remain in place.
The flag is opt-in. The original presentation and default Modern lighting do
not change.

At the authenticated PC34 T447 Mummy frame, the billboard faces the camera,
while the default light points away from its normal. The trial lights that
surface without a near-camera point light. Against the same original-media
Classic frame, the Mummy RGB MAE falls from 32.299 to 22.646 and the full
object-region MAE falls from 62.074 to 56.667. Static-region MAE changes
from 74.038 to 75.873; the earlier opt-in point-light trial raised it to
98.118. The surrounding floor's MAE rises from 87.520 to 94.014, so the
trial does not claim whole-scene color parity.

The T447 original-media capture retains its exact Mummy, button, item, and
door-frame masks. CPU and hidden OpenGL full-grid object masks match exactly,
with HDR MAE 0.0036. The original-media floor-weapon and Arrow-flight probes
also retain exact CPU/OpenGL object masks and an unchanged Classic HUD with
this flag enabled. Those probes establish geometry and ownership at other
camera directions; their color is not yet a parity oracle.
