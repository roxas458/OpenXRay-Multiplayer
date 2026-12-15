# Manual validation: 0.4.5

Protocol v4 uses header OX4 and a 39-byte pose. Body yaw is signed centidegrees, locomotion and direction are bounded enums. Unknown values and old wire versions are rejected. There is no backwards compatibility with v3; update host and client together.

Source tests cover roundtrip, malformed motion fields, shortest arc yaw interpolation and state relay. Run core, native Linux and Windows workflows manually; no push trigger. After building, retest visibility from 0.4.3, transient reconnect from 0.4.4, and observe rotation, walk/run/sprint, crouch, jump/fall/landing and directional movement on both peers. Animation names and selection are model-dependent. Short actions can be missed between pose samples; reliable discrete action replication is a future task. No synchronized physics or inventory is implemented. No build or real game test of this revision has been run.
