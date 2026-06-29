<p align="center">
  <img width="474" height="30" alt="extreme digital game engine" src="https://github.com/user-attachments/assets/f677273e-6ab8-4518-9a09-03bc8c94df9c" />
</p>

# Development Log

## 1. Platform Hardware Abstraction Layer - Commit no. 9
After the CMake setup, implementing the platform hardware abstraction layer followed. In the future EDGE will power cross platform games. The internal systems of the engine will need a way to communicate with various hardware methods of different platforms, therefore the HAL architecture is necessary to decouple the core loop from third-party libraries.
  #### 1. Platform Abstraction `IPlatform`
  - The abstract base class `IPlatform`, which defines a standard, pure virtual interface for essential engine tasks, is introduced.
  - It enforces a unified interface for handling:
    - **Initialization & Cleanup** - Handling subsystem bootups and clean context destruction.
    - **Window Management** - Creating displays and swapping framebuffers `SwapBuffers`(*to-do*).
    - **Input & Events** - Pumping and polling window events in a library-agnostic format.
    - **Timing** - Fetching high-resolution system timestamps for delta time calculations.

  #### 2. `Event` System
  - The `edge::Event` struct was implemented to keep third-party dependencies completely hidden from the rest of the engine.
  - It uses a memory efficient union approach:
    - **Shared Memory** - An event can't be two things at once. Due to this, all specific event payloads (mouse, keyboard, window resize) share the exact memory footprint.
    - **Explicit Typings** - An internal `EventType` enum tags the current payload, allowing engine subsystems to safely query data (keycodes or cursor coordinates) without allocating new heap memory.
   
  #### 3. Concrete Implementation
  - `SDLPlatform` is the engine's first platform. It inherits `IPlatform` and handles the low level heavy lifting.
    - **The Factory Patern** - The engine initializes its platform through a static factory method `IPlatform::Create()`, which returns a `std::unique_ptr<IPlatform>`.
    - **Event Translation** - Inside `SDLPlatform::PollEvent`, raw `SDL_Event` packages are captured, translated into custom `edge::Event` equivalents, and safely passed up to the main engine loops.


## 2. Logging System - Commit no. 9
Before advancing the engine loop, a custom logging system was implemented to provide robust error reporting and automatic diagnostic tracking. Modern C++ utilities and zero allocation streams are used instead of traditional, heavy runtime string copy operations so that the engine can maintain high performance during gameplay.
  #### 1. System Infrastructure `Log`
  - The static `Log` class handles lifecycle initialization, file stream routing, and safe background console printing.
  - It exposes explicit engine control via:
    - **Initialization** `Init` - Cleans and opens a dedicated output stream to `edge.log`, wiping previous session logs using `ios::trunc` to preserve runtime workspace clarity.
    - **Shutdown** `Shutdown` - Safely flushes remaining cache strings and closes active disk pipelines to prevent background data corruption.
    - **Global Preprocessor Macros** - Wraps calls in shorthand variants eg. `EDGE_LOG_INFO`, `EDGE_LOG_ERROR` to maximize code scannability across engine source code.
   
  #### 2. Advanced C++ Subsystems
  - The logging architecture leverages compile-time safety and strict visibility control:
    - **Automated Metadata** `std::source_location` - Injects the active caller file name and line number implicitly. This eliminates obsolete preprocesser line tracking macros.
    - **Memory-Isolated File Storage** - The system wraps the `ofstream` file handle in an internal anonymous namespace. This completely blocks conflicting link-time leaks between source files.
    - **Optimized Memory Transfers** - Passes runtime messages strictly using `std::string_view`, protecting the engine loop from perfomance-crippling heap allocations.
   
  #### 3. Execution Pipeline & Output Format
  - Every active message passing through `Log::Print` undergoes a multi-stage compilation before final hardware delivery:
    - **Dual-Stream Level Routing** - Severe errors route instantly to the standard hardware error stream `std::cerr`, while debugging telemetry passes safely through standard system output `std::cout`.
    -  **Visual Parsing Format** - Content synthesizes chronologically using short time blocks and automatic path-stripping into a distinct, highly visible layout:
      `[SDLPlatform.cpp:24]
[17:30:12] [ INFO ] Logging System Initialized.`

## 3. File System Utilities - Commit no. 9
  Following the diagnostics implementation, a static `FileSystem` utility was introduced to provide an engine-wide interface for Disk I/O, asset tracking and directory handling. The system abstracts away underlying platform differences and standard library quirks, establishing a unified pipeline for reading assets, writing configurations and scanning data folders.
  #### 1. Interface Architecture `FileSystem`
  - The purely static `FileSystem` class exposes standard data manipulation methods without requiring object instantiation.
  - It exposes a unified framework for engine subsystems:
    - **Existence Verification** `Exists` - Performs rapid system file and folder integrity checks.
    - **Safe File Loading** `ReadTextFile` - Validates targets before loading data streams to prevent engine initialization faults.
    - **Configuration Tracking** `WriteTextFile` - Exports structired runtime data directly to physical files.
    - **Asset Discovery** `ListDiscovery` - Scans assert folders dynamically to automate engine resource loading routines.
  
  #### 2. Technical Safeguards & Standardization
  - The implementation integrates modern C++ file management techniques to preserve speed and file safety:
    - **Direct Memory Streaming** - Bypasses high-level loop extraction by dumping text data straight from hardware into a low-level buffer pool `rdbuf()`, cutting execution latency.
    - **Binary Streaming Enforcement** - Utilizes `ios::binary` tracking during text extraction. This bypasses destructive operating system line-ending conversions.
    - **Memory-Safe Transformations** - Translates incoming string paths strictly using explicit `std::string(path)` copies. This completely eliminates structural null-termination bugs associated with naked `string_view.data()` pointers.

  #### 3. Diagnostics Warnings & Failures
  - The FileSystem pipeline ties directly back to the logging architecture to handle faults without crashing:
      - **Missing Targets** - Triggers sever engine warnings `EDGE_LOG_ERROR` if vital asset packages are corrupt or missing.
      - **Directory Integrity Guard** - Validates paths via `fs::is_directory` inside list searches, logging explicit telemetry warnings `EDGE_LOG_WARN` if directory targets vanish.

## Custom Memory Management - Commit no. 10
To protect the engine loop from heavy runtime heap fragmentation and erratic frame rate stalls caused by traditional operating system allocation operators (`new` & `malloc`), a centralized Memory Manager was engineered. This layer relies on a single-allocation paradigm that claims a master memory block upon initialization, partitioning it into virtualized memory structures tailored to distinct sytsem lifecycles.

  #### 1. Central Administrator `MemoryManager`
  - The static `MemoryManager` controls the engine's memory budget, eliminating runtime OS memory requests.
  - It enforces a unified lifecycle framework:
    - Single OS Allocation `Initialize` - Obtains the raw global memory pool exactly once via `std::malloc`, wiping out possibility of mid-game memory request delays.
    - Single OS Deallocation `Shutdown` - Sweeps all active child allocators and calls `std::free` exactly once on the master pool, guaranteeing a zero-leak termination footprint.
    - Subsystem Budgeting `AllocateBlock` - Segregates the master pool into localized blocks via 16-byte aligned bump allocation to feed incoming system requests.
    - Diagnostic Telemetry `PrintMemoryStats` - Tracks memory consumption across named engine strings via an internal `std::unordered_map`, dumping formatted asset metrics upon shutdown.
   
  #### 2. Specialized Allocators
  - The manager interfaces with three distinct allocator subsytems stored inside a global lifecycle vector `s_Allocators`:
    - `LinerAllocator` (The Arena) - Slides a pointer forward sequentially. Individual frees are disallowed, calling `Reset` instantly flushes the entire pool back to 0 bytes. This is an O(1) operation.
    - `StackAllocator` (The LIFO Stack) - Follows standard stack behaviour with structural rollback markers. Systems call `GetMarker` to log states, `FreeToMarker` to snap memory back to localized checkpoints without fragmenting data spaces.
    - `PoolAllocator` (The Chunk List) - Divides a raw layout block into uniform memory slices optimized for homogenous objects. It relies on an intrusive link framework `Node` embedded directly within inactive memory chunks to execute arbitrary out-of-order frees at O(1) latency with 0% runtime tracking overhead.
   
  #### 3. Low-Level Integrity Protections
  - Mathematical and mechanical constraints are injected into the memory tier to catch programming faults early:
    - **Bitwise Alignment Rounding** - Uses swift bitwise math `& ~(alignment - 1)` inside linear, stack and manager subsystems to round addresses up to clean hardware boundaries.
    - **Pool Node Padding Protection** - Forces user chunk dimensions to meet a minimum threshold of `sizeof(Node)` and mandates uniform 8-byte steps to prevent intrusive list data from spilling into active component slots.
    - **Bound Assertions & Out-Of-Memory Tracing** - Intersects directly with the logger, pushing descriptive alerts `EDGE_LOG_ERROR` mentioning secific system names if a asubsytem tries to overflow its assigned workspace parameters.

## 4. SIMD-Accelerated Math Library - Commit no. 11
After the memory suite, the core mathematical backend `edge::math` was engineered. To meet modern game performance standards, the library entirely bypasses scalar floating-point math where possible. It leverages highly specialized architecure intrinsics to execute multi-component calculations in single CPU clock cycles.

  #### 1. Vector Pipeline Foundations `Vec2`, `Vec3`, `Vec4`
  - Compiler features are used in data layout designs to ensure rigorous hardware mapping and optimal perfomance:
    - **Memory-Mirrored Unions** - Structure attributes reveal anonymous coordinate aliases (`x,y,z,w`/`u,v`) sitting directly on top of raw arrays. This provides zero memory bloat and semantic flexibility.
    - **Strict Hardware Alignment** - Objects enforce explicit `alignas(16)` boundaries, allowing data to stream directly into 128-bit hardware registers without triggering unaligned memory load CPU exceptions.
    - **The Padding Vector Dilemma** - While `Vec4` perfectly fills a 128-bit track, `Vec3` integrates an explicit 4-byte `pad` variable. This matches structural dimensions to the SIMD pipeline width at the cost of one dead lane.

  #### 2. Cross-Platform SIMD Bridges & Microarchitectures
  - The library acts as a HAL, evaluating target system flags in `MathBase.h` to select the fastest execution routes:
    - **Intel/AMD x64 `EDGE_ARCH_X64`** - Maps structures to `__m128` types and uses SSE/SSE4.1 intrinsics. Operations like `_mm_dp_ps` handle 4-lane dot products natively inside the hardware pipeline.
    - **ARM64/Apple Silicon `EDGE_ARCH_ARM64`** - Translates math to `float32x4_t` NEON layouts. It employs specialized instructions like `vaddvq_f32` and `vtrnq_f32` to optimize horizontal additions and matrix transpositions.
    - **Reciprocal Approximation Refinement** - Vector normalization loops swap heavy division routines for hardwired lookup table estimations via `_mm_rsqrt_ps` (x64) and `vrsqrteq_f32` (ARM64). Precision loss is corrected using a single, vectorized 1-step Newton-Raphson iteration.
   
  #### 3. High-Level Spatial Transforms `Mat4`, `Quaternion`, `Spline`
  - Linear algebra operations are optimized for high-perfomance physics, culling and camera transformations:
    - **Column-Major Matrix Combinations** - `Mat4` groups transformations into sequrntial `Vec4` column tracks. Basic operations utilize inlined header operators, unrolling linear combinations straight into register streams.
    - **Gimbal-Safe Rotations** - The `Quaternion` structure manages rotational orientations natively, eliminating axis collapse. `RotateVector` is optimized down to two cross-products and minor additions, cutting standard Hamilton product instructions in half.
    - **The Dual-Cover & Infinity Slerp Threshold** - Spherical interpolation `Slerp` handles negative dot-product hemispheres by forcing the shortest path trajectory. It smoothly shifts a standard linear blend `Lerp` past a `0.9995f` parallel alignment threshold to prevent zero-division failures.
    - **Parametric Spline Optimization** - `Spline` utilities handle Bezier and Catmull-Rom paths. The Catmull-Rom equations are groupoed by control points instead of polynomial powers. This transforms heavy vector arithmetic into four simple scalar weight multiplications and three vector additions.

  #### 4. View Frustum Visibility & Geometry Culling
  - To protect the graphics pipeline from processing out-of-screen assests, a spatial geometry testing framework was built on top of the SIMD math infrastructure. This system allows the CPU to discard entire meshes before their data ever travels over the PCIe bus to the GPU.
    - **Volumetric Infrastructure** - Core spatial primitives (`Ray`, `AABB`, `Plane`) track collision and intersection spaces. `Plane` instances preserve normalized direction states, mapping the scalar parameter distance `d` directly to the absolute origin coordinate space.
    - **The Inverse Default State** - Uninitialized `AABB` instances initialize their `min` vector to `float_max` and their `max` vector to `float_min`. This creates an inverted bounding box that automatically snaps tightly around the very first coordinate passed to `Encapsulate`.
    - **The Positive Extreme Vertex Shortcut** - Rather than testing all 8 corners of an `AABB` againts the 6 planes of a camera frustum, `IsAABBVisible` isolates the single corner extending furthest along the plane normal vector. If this single vertex sits behind the plane, the entire box is discarded using one dot product test per plane.
    - **The Gribb-Hartmann Extraction Matrix** - The `Frustum` module extracts all 6 view clipping planes directly out of a composite column-major View-Projection `vp` matrix. The calculations target modern DirectX 11/12 and Vulkan clip-space specifications (0 ≤ z ≤ w).
    - **The Division-Free Slab Method** - Ray-vs-AABB intersections employ the Kay-Kajiya slab overlapping method. The `Ray` constructor precalculated and cached an `invDirection` (1.0f/direction) vector protected by a `1e-6f` epsilon guard. This replaces six slow division operations with fast scalar multiplications inside the loop, while eliminating 0.0f / 0.0f `NaN` traps caused by axis-parallel rays.

  #### 5. Validation & Telemetry Benchmarks
  - To verify structural accuracy and measure hardware execution speedups, a custom regression and profiling suite was introduced in `MathTests.cxx`. This module tests math correctness while comparing SIMD execution times against reference scalar layouts.
    - **Assertion & Validation Matrix** - Universal framework macros (`EXPECT_NEAR`) match runtime output values against rigorous mathematical thresholds within a strict `1e-5f` epsilon margin. The suite validates component multiplication, full dot product accumulations, 90-degree vector orientation shifts executed via Axis-Angle quaternions and identity vector coordinate transformation mapping.
    - **Dead-Code Elimination Override** - To record accurte hardware metrics, the benchmarking loop targets loop-carried dependencies, preventing the compiler from optimizing away the test payload. The test explicitly prints the final accumulators to standard console streams, forcing the compiler to build and execute the entire profiling loop instead of discarding unread variables during optimization sweeps (`-03`).
    - **The Register Advantage** - By packing operations into inlined structures, data remains permanently in the CPU's 128-bit hardware registers, avoiding stack access delays.
  - The benchmark suite completed 10,000,000 iterations, yielding a 2x performance bump.

## 5. Multi-Threaded Job System - Commit no. 12
The task scheduling layer `edge::job` was designed after the mathematics library. The approach totally eliminates typical mutex locks on execution pathways in order to fully saturate modern multi-core CPUs without causing significant operating system scheduling delays. It levarages a specialized, cache-aligned work-stealing architecture that ensures near-zero memory bus congestion and predictable task execution.

  #### 1. Hardware Geometry & Cache Line Allocation `Job`, `Counter`
  - Modern CPU cache behaviours dictate the structural layout of data primitives, forcing rigorous layout rules to prevent perfomance degradation:
    - **Strict Cache-Line Packing** - Primitives enforce explicit `alignas(64)` boundaries, matching stnadard L1 cache line geometries. This structure bounds both the `Job` and `Counter` to exactly 64 bytes, mathematically eliminating false sharing across adjacent CPU cores.
    - **Zero-Allocation Inline Scratchpads** - The `Job` layout integrates a 16-byte aligned `inlineData` stracth array. If task payloads fit within this boundary, `StoreData<T>()` performs a raw, type-safe copy directly into the job memory block, completely bypassing heap allocations (`malloc`/`new`) during high-frequency job submissions.
    - **SIMD Alignment Guarantee** - Static assertions guarantee that `inlineData` begins precisely at a 16-byte offset within the 64-byte block. This layout allows task callbacks to stream and unpack aligned SIMD vectors without triggering hardware memory access faults.

  #### 2. Fine-Grained Atomic Synchronization Models
  - Cross-thread communication avoids heavy sequential consistency where possible, using localized memory fences to establish precise ordering boundaries:
   - **The Initial Setup Relaxation** - Spawning task sequences configures initial trackers using `memory_order_relaxed`. This prevents performance penalties on the memory bus before tasks are published to execution pathways.
   - **The Release-Fence Signal** - When a worker finishes a job, it completes its structural writes and decrements the tracking instance using `memory_order_release`. This operation acts as a memory barrier, ensuring all data generated by the task is flushed and visible before the counter drops.
   - **The Acquire-Fence Synchronization** - Threads waiting for completion continuously poll the tracking instance using `memory_order_acquire`. When the read evaluates to zero, it synchronizes with the worker's release fence, allowing the waiting thread to safely consume the generated data without race conditions.

  #### 3. Lock-Free Work-Stealing Architecture `WorkStealingQueue`
 - Load balancing is managed using a decentralized, custom variant of the Chase-Lev deque. This design handles concurrent operations across multiple cores purely through atomic index manipulation:
  - **Infinite Bitwise Modulo Indirection** - The local array queue size is strictly constrained to a power of two. This configuration swaps heavy arithmetic modulo instructions for fast bitwise masks (`index` & `m_Mask`), allowing tracking pointers to grow infinitely and wrap naturally without overflow checks.
  - **The Core Interconnect Partition** - Private worker tracking indices are explicitly isolated on spearate cache lines using `alignas(64)`. The owner thread modifies `m_Bottom`, while the thief thread mutates `m_Top`, preventing inter-thread cache-line invalidation loops during contionuous execution.
  - **The One-Item Tiebreaker CAS** - The owner pops tasks from `m_Bottom` for maximum L1 cache locality, while thieves steal from `m_Top` to minimize conflict. When exactly one item remains, both paths converge on a strict `compare_exchange_strong` on `m_Top` using `memory_order_seq_cst`, resolving the race condition without locks.
 
  #### 4. Distributed Routing Fallback & Global Overflow
 - To handle massive job surges without running into buffer overruns, a synchronized fallback hierarchy coordinates the main thread and worker loops:
  - **The Fast-Path Thread-Local Router** - Worker threads identify themselves instantly using a zero-overhead `thread_local` ID lookup. Submitting tasks from a worker routes jobs straight to the bottom of its private queue via `PushBottom()`, bypassing global locks.
  - **The Monotonic Mutex Fallback** - When a local queue hits its 8192-job capacity, `KickJobs`  triggers a fallback path. It secures the global `m_GlobalQueueMutex` and transfers the remaining array segment into `m_GlobalQueue` under a single lock block, ensuring accurate, uncorrupted batch accounting.
  - **The Help-While Waiting Exit Pattern** - Calling `WaitForCounter` prevents the thread from freezing. The thread enters an execution loop, pulling from its own queue, stealing from others or draining the global queue. It verifies completion using an immediate `if (counter->Load() <= targetValue) return;` check right after task processing to avoid loop lifelocks.
  - **The Atomic Mirror Wake Predicate** - To prevent idle worker threads from consuming CPU cycles, workers sleep via `m_WakeCondition`. To bypass undefined behaviour caused by checking `std::vector::empty()` concurrently, the system uses an atomic mirror counter (`m_GlobalQueueCount`). Workers evaluate this safe counter inside the sleep predicate eliminating lost-wakeup races entirely.

  #### 5. Verififcation & Telemetry Stress Tests
- To confirm data visibility, detect deadlocks and measure scaling efficiency across cores, a custom stress suite was deployed inside `JobSystemTests.cxx`. The suite validates runtime correctness while comparing multi-threaded throughput against raw sequential execution loops.
  - **The Acquire-Release Integrity Assert** - The suite kicks 10,000 parallel jobs that increment an atomic accumulator. It forces an acquire-fence barrier right before reading the total sum, verifying that relaxed operations are fully flushed to the main thread.
  - **The Dynamic 1-Million Job Stress Matrix** - Over 10 continous frame blocks, the suite kicks 100,000 jobs per frame in tight 1,000-job chunks, intentionally forcing local queues to overflow into the global vector. Memory safety is preserved by binding the lifetimes of job arrays, stack counters and accumulators to the localized frame scope via `std::make_unique<Job[]>`, preventing stale, cross-frame dangling pointer contamination.
  - **The Total Memory Reconciliation** - A unified memory telemetry suite tracks allocations from engine initialization to shutdown. Following the completion of all parallel stress branches, the custom `MemoryManager` registers exactly 0 bytes used, verifying that the entire multi-threaded lifecycle runs entirely leak free.
- The multi-threaded execution pass processed 1,000,000 operations across 4 workers, yielding  a 3.95x performance speedup.

## 6. Render Hardware Interface & Indexed Quad Presentation - Commit no. 14
Following the validation of the logging and platform layers, a modern, high-perfomance RHI was introduced. To avoid polluting the application logic with direct graphics driver calls, a strict hardware abstraction layer was implemented to decouple game execution from low-level OpenGL and Vulkan APIs. By enclosing hardware states completely behind portable interfaces, the engine loop remains pure, safe and multi-backend ready.

   #### 1. RHI Interface Abstraction Layer
  - A base pure-virtual object interface architecture was intorduced to standardize graphic commands:
    - `IRHIDevice` - This central resource factory manages the creation, tracking and teardown of Buffers, Textures, Shaders and Pipelines without revealing concrete backend allocations.
    - `IRHICommandBuffer` - This interface abstractly records structural frame render passes, viewport scissor modifications and pipeline state changes.
    - `RHITypes` - This module maps out uniform engine typings usch as `RHIFormat` and `RHIBufferUsage`. It utilizes modern C++ `<type_traits>` to securely overload bitwise operators on scoped `enum class` types, allowing engine configurations to safely combine descriptor bitmasks.
    
   #### 2. The OpenGL Backend Architecture
  -  A fully operational, thread-safe OpenGL 4.0 Core Profile recording system was implemented:
     - **Deferred Lambda Command Queue** - Because OpenGL executes driver commands instantly, `GLCommandBuffer` utilizes a custom deferred execution queue. Hardware functions are captured inside anonymous C++ lambdas (`m_Commands.push_back`) during recording and are sequntially flushed onto the GPU thread only when `Execute()` is evaluated.
     - **Dynamic Hardware State Pipeline** - The `GLPipeline` was modified to dynamically read portable RHI descriptors on binding. It instantly translates abstract properties into native graphics commands, setting backface culling (`glCullFace`), depth-testing (`glDepthFunc`) and automatic vertext strides (`glVertexAttribPointer`).
     - **Context Depth Allocation** - The `GLDevice` context generation block was updated to request an explicit 24-bit window depth buffer channel from SDL3 (`SDL_GL_DEPTH_SIZE, 24`), which allows for accurate fragment sorting behind a defferred `GL_DEPTH_BUFFER_BIT` clearance loop.
     
   #### 3. The Vulkan Backend Architecture & Explicit Resource Tasks
  - A corresponding explicit Vulkan infrastructure was established, validating portable descriptors against low-level graphics memory requirements:
     - **Physical Image Allocation** - The `VulkanSwapchain` was updated to explicitly allocate an internal 32-bit float depth asset attachment (`VkImage` with `VK_FORMAT_D32_SFLOAT`). This is backed by dedicated device-local memory (`VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`) and mapped as subpass Attachment Index `1` for true 3D clipping operations.
     - **Memory Lifecycle Fix** - A non-owning constructor track was introduced inside `VulkanRenderPass` to cleanly separate material render passes from swapchain lifecycle maps. This successfully eliminated a dangerous driver double-free vulnerability during shutdown.
     - **Implicit Staging Transfers** - Modern multi-phase image pipeline barriers were enclosed inside `CopyBufferToTexture`. This seamlessly transitions images through hardware layouts (`UNDEFINED` -> `TRANSFER_DST_OPTIMAL` -> `SHADER_READ_ONLY_OPTIMAL`) and implicitly automates downscaled mipmap generation blits (`vkCmdBlitImage`) whenever a texture description requests multiple mip levels.

   #### 4. High-Resolution Frame Timing & Validation
  - A high-performance system frame counter was integrated directly inside the main `Core.cxx` execution loop.
  - Utilizing library-agnostic `GetTime()` calculations, exact delta times are benchmarked, and hardware frame stats (FPS metrics and frame latency timelines in milliseconds) are printed to the console log every second.
  - The integrity of the depth clearing, index array streaming, and culling abstraction paths on the GPU hardware was verified via custom geometric culling tests.
  - The engine launches smoothly, outputs zero validation layer faults, and executes a crisp, hardware-accelerated textured quad at 300+ frames per second.