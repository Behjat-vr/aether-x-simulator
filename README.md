# AETHER-X v2 // Real-Time Multi-Physics GPU Super-Simulator

Interactive WebGL2 GPU physics laboratory + Unreal Engine 5 C++/HLSL port:

1. **General Relativity & Binary Black Hole Merger**: Kerr null-geodesic raymarching, Bardeen-Press-Teukolsky exact ISCO, Novikov-Thorne Doppler-beamed accretion plasma ($I \propto g^4$), Post-Newtonian Peters-Mathews binary inspiral $\to$ coalescence $\to$ QNM ringdown, LIGO gravitational-wave strain ($h_+, h_\times$) oscilloscope & chirp sonification, and 3D RK4 orbital probes.
2. **Navier-Stokes CFD & 2D Magnetohydrodynamics (MHD)**: Vector-potential $A_z$ induction ($\nabla \cdot \mathbf{B} \equiv 0$), Lorentz force ($\mathbf{J} \times \mathbf{B}$), Harris current-sheet magnetic reconnection, Alfvén plasma wind tunnel, NACA-0015 airfoil, and 32-iteration Jacobi Pressure-Poisson solver per frame.
3. **2D Quantum Mechanics (TDSE)**: 9-point isotropic symplectic Leapfrog Schrödinger wavepacket solver, Young's double-slit, quantum tunneling, Bragg crystal scattering, and Born-rule Monte Carlo wavefunction collapse.
4. **Unreal Engine 5 Port (`unreal/`)**: `AetherRelativisticMHD.ush` HLSL library + `ADFAetherSingularity` C++ Actor.
