# Stage 12F.3 — transfer pacing update (partial Stage 12F.3)

Apply after Stage 12F.2. The transport route beyond East Coastal bay is unchanged.

Interplanetary transfer default: Fast (45 seconds of unpaused play plus 6 seconds if a departure-window wait is required). Press T or the Travel speed action to cycle Fast -> Express -> Scenic -> Fast. Express: 24 seconds plus up to 3 seconds waiting. Scenic: 90 seconds plus up to 12 seconds waiting. Countdown is to orbital arrival, not ground touchdown. It pauses in blocking menus and long frame stalls can extend wall-clock time.

The original simulated transfer duration, trajectory sampling, fuel expenditure and arrival burns are preserved. A smooth sixth-order endpoint easing curve gives departure and arrival extra screen time. The local flight/landing physics and terrestrial world are unchanged. Existing stellar home capture is not implemented by this patch; the tested homeward capture is the Lumera return.

Verification: seven registered targeted tests passed, including transfer planning/execution/chart, new pacing regression (seven destinations across three speeds, lunar return and 60 FPS test), seven full recovery cases, eight booster profiles and the existing integrated inland transport test. Raylib/Windows graphical build and live visuals could not be verified in this environment.
