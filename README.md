\# Desktop Pet: A System-Aware Interactive Companion in C/C++



A lightweight, transparent-overlay desktop companion application developed in C/C++ (Native Win32 Core + C++/CLI Windows Forms) for \*\*Computer Programming and Application\*\* at National Central University.



\- \*\*Author:\*\* Shao-Kai Huang (114502574), Dept. of CSIE, NCU

\- \*\*Online Doxygen Documentation:\*\* `https://<你的帳號>.github.io/<Repo名稱>/`

\- \*\*Demo Video (YouTube):\*\* \*(Step 3 錄完補上)\*



\## Architecture (Two-Tier Decoupled Design)

\- \*\*`namespace DesktopPetCore`\*\* (Pure Native C++):

&#x20; - `DesktopEntity` / `CompanionPet`: Abstract base class \& polymorphic entity movement.

&#x20; - `SystemMonitor`: Native Win32 telemetry (CPU%, RAM%, Battery/AC, Local Time, KPM, Foreground Window bounds).

&#x20; - `NetworkMonitor`: Asynchronous ICMP ping worker (`IcmpSendEcho`) isolated via Pimpl + `std::thread` + `std::atomic`.

&#x20; - `PetBrain`: Priority-ordered Finite State Machine (FSM) with hysteresis, 3-stage evolution, Mega Charizard X/Y, and safe Recycle Bin file feeding (`SHFileOperationW`).

\- \*\*`namespace CppCLRWinFormsProject`\*\* (C++/CLI WinForms):

&#x20; - `Form1` \& `AuraOverlayForm`: Borderless transparent overlay, click-through full-screen Mega aura effects, interactive level widget, and Mock Mode HUD simulator (backdoor keys).



\## Build Requirements

\- Windows 10/11 + Visual Studio 2022 (with C++/CLI support)

\- Note: `NetworkMonitor.cpp` is configured with \*\*No CLR Support\*\* and \*\*Not Using Precompiled Headers\*\* for pure native `std::thread` compilation.

