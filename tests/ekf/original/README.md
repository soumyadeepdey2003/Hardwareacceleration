# Original EKF GPU tests

Run from the project root:

```powershell
.\scripts\run\test_original_ekf_gpu.ps1
```

Compile the CUDA implementation:

```powershell
.\scripts\run\build_original_ekf_gpu.ps1
```

A missing CUDA device is a skipped test, not a successful test.

The complete numerical equivalence test must compare all six state
elements and all three covariance blocks against the existing CPU
reference implementation.
