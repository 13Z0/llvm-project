! Test that -fopenacc together with an offload target creates the OpenACC
! offloading toolchain: there is a single host compilation, and the link goes
! through the linker wrapper.

! Nothing is offloaded without an offload target or architecture.
! RUN: %flang -### -fopenacc --target=x86_64-unknown-linux-gnu -nogpulib %s \
! RUN:   2>&1 | FileCheck %s --check-prefix=NO-OFFLOAD
! Only flang offloads OpenACC so far.
! RUN: %clang -### -fopenacc --offload-arch=sm_80 \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib -x c %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=NO-OFFLOAD
! NO-OFFLOAD-NOT: clang-linker-wrapper


! A single host job is created without a device compilation job.
! RUN: %flang -### -fopenacc --offload-arch=sm_80 \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=NVIDIA
! RUN: %flang -### -fopenacc --offload-targets=nvptx64-nvidia-cuda \
! RUN:   --offload-arch=sm_80 --target=x86_64-unknown-linux-gnu -nogpulib %s \
! RUN:   2>&1 | FileCheck %s --check-prefix=NVIDIA
! RUN: %flang -### -fopenacc --offload-targets=nvptx64-nvidia-cuda \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=NVIDIA
! NVIDIA: "{{[^"]*}}flang{{[^"]*}}" "-fc1" "-triple" "x86_64-unknown-linux-gnu"
! NVIDIA-SAME: "-fopenacc"
! NVIDIA-NOT: "-triple" "nvptx64-nvidia-cuda"
! NVIDIA: "{{[^"]*}}clang-linker-wrapper{{[^"]*}}"
! RUN: %flang -### -fopenacc --offload-arch=gfx90a \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=AMD
! RUN: %flang -### -fopenacc --offload-targets=amdgcn-amd-amdhsa \
! RUN:   --offload-arch=gfx90a --target=x86_64-unknown-linux-gnu -nogpulib %s \
! RUN:   2>&1 | FileCheck %s --check-prefix=AMD
! AMD: "-fc1" "-triple" "x86_64-unknown-linux-gnu"
! AMD-NOT: "-triple" "amdgcn-amd-amdhsa"
! AMD: clang-linker-wrapper

! Only a single architecture is supported.
! RUN: not %flang -### -fopenacc --offload-arch=sm_70 --offload-arch=sm_80 \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=MULTI-ARCH
! MULTI-ARCH: error: OpenACC offloading supports a single '--offload-arch' value

! An architecture that is not known is diagnosed.
! RUN: not %flang -### -fopenacc --offload-arch=bogus \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=BAD-ARCH
! BAD-ARCH: error: failed to deduce triple for target architecture 'bogus'

! OpenACC cannot be combined with OpenMP offloading.
! TODO in the future, we need a way to express:
!  - Non-offloading OpenMP and offloading OpenACC
!  - OpenMP and OpenACC both in offloading mode
! RUN: not %flang -### -fopenacc -fopenmp --offload-arch=sm_80 \
! RUN:   --target=x86_64-unknown-linux-gnu -nogpulib %s 2>&1 \
! RUN:   | FileCheck %s --check-prefix=MIX
! MIX: error: mixed OPENMP and OPENACC offloading compilation is not supported
