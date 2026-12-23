# Modern camera-cut motion reset

DM1 party moves and turns are discrete pose changes. The opt-in Modern presenter already classifies any changed party cell or yaw as a camera cut and resets temporal history. It previously passed the old pose to the velocity renderer on that same frame. With TAA disabled, the independent 0.20 motion-blur setting could then smear the new scene by up to eight pixels, despite there being no exposed intermediate camera motion.

The host now sets the previous camera position and yaw to the new pose on a cut, before CPU or GPU rendering. Jitter and temporal-history resets retain their existing handling. Ordinary no-cut velocity, including moving primitives, is unaffected. Classic presentation, gameplay, and source-art guards are unchanged.

The hidden 96×64 GL smoke fixture renders the same corridor with an artificial 90-degree previous yaw and then with the previous pose reset. It asserts the cut velocity exceeds eight pixels, the reset velocity falls below 0.1 pixel, and the 0.20 motion-blur difference falls correspondingly. This verifies the velocity and postprocess contract independently of the host branch. The fixture ran with assertions enabled; the host source also passed a syntax compile. A full app build was unavailable during this isolated check because the shared disk reached capacity.
