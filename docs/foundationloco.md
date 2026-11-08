# FoundationLoco deployment metadata

`anakin_sdk/foundation_profile.hpp` contains the approved checkpoint's 29 named default
positions, action scales and PD gains, plus its policy/contract/checkpoint identities.
`profiles/foundationloco.observations.json` is the exact deployment bundle sidecar;
the SDK-local standard-library generator verifies its independently pinned SHA256.
SDK configure checks the committed header against that contract, without reading MC
or loading a policy/runtime dependency. Regenerate deliberately with
`python3 scripts/generate_foundation_profile.py` after reviewing an approved release change.

`g1_deployment_v1` selects Foundation gains for `foundationloco` and exactly the existing
merged gains for `asap_loco` / `asap_cr7`. Old gain profile IDs remain available for
legacy models. Select gains from the model actually producing the PD target, including
source continuation and a cached handover target. The normal deployment uses
`g1_sdk_pd_v1` / `PD_REFERENCE`; model default does not grant execution authority.

Foundation requires the direct torso field and receive-time budgets documented in
`contract.md`. A missing or expired direct torso sample is never replaced by pelvis
IMU, FK, or another policy. Kinematics and policy inference remain MC responsibilities.
