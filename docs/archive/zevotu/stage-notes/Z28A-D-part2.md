# Z28A–D cumulative part 2
Baseline: uploaded project (7), plus all five files from foundation package.
- Menu Return and keyboard B now share AerospaceView::requestReturn, including EVA, descent, active transfer and landed guards.
- Lunar return hands the actual analytical endpoint and tangential direction to home Flight; no fixed +X position reset. Circularization is impulsive and uses the existing arrival burn budget.
- Stellar return is explicitly blocked at the local-frame handoff, rather than fabricating a home orbit. Moving-body rendezvous, local escape/capture, surface ascent and unified rendering remain outstanding.
- Five standalone C++17 executables compiled and passed: test_z28_home_capture, test_z28_trajectory, test_transfer_execution, test_transfer_planning, test_z26_return. Synthetic fuel; no Windows or graphical integration test.
