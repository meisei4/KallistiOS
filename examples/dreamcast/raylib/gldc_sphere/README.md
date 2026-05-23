# GLdc sphere
Testing GLdc vertex structure observations with a minimal raylib + GLdc Dreamcast sphere scene

The main comparison is:
- 64-byte vertex path: 
    - `GLdc master` at `e5226d9bb5003742ce62c45aa8752cefb03fadd7`
- 32-byte vertex demo path
    - `GLdc demo-32-byte-vertex` at `48132c4694d373a5aa3a1b35d73225299e9edd42`

### submodules
```bash
git submodule sync --recursive
git submodule update --init --recursive GLdc raylib_dc
```

### 64-byte vertex: https://gitlab.com/meisei4/GLdc/-/tree/master
```bash
# from inside examples/dreamcast/raylib/gldc_sphere
git -C GLdc fetch origin
git -C GLdc checkout master
git -C GLdc reset --hard e5226d9bb5003742ce62c45aa8752cefb03fadd7
```

### 32-byte vertex: https://gitlab.com/meisei4/GLdc/-/tree/demo-32-byte-vertex
```bash
# from inside examples/dreamcast/raylib/gldc_sphere
git -C GLdc fetch origin
git -C GLdc checkout demo-32-byte-vertex
git -C GLdc reset --hard 48132c4694d373a5aa3a1b35d73225299e9edd42
```

## Build / run
```bash
make clean # cleans build artifacts
make # generates elf
make run # cleans everything -> rebuilds -> runs flycast if available
```

## Hardware deploy
```bash
# replace <IPtail> and <path-to-cloned-KOS-repo> accordingly
dc-tool-ip -t -f "192.168.128.<IPtail>" \
  -m "/<path-to-cloned-KOS-repo>/KallistiOS/examples/dreamcast/raylib/gldc_sphere/romdisk" \
  -x "/<path-to-cloned-KOS-repo>/KallistiOS/examples/dreamcast/raylib/gldc_sphere/gldc_sphere.elf"
```

### OBSERVATIONS draft tables + videos:

64 byte Vertex
```bash
triangles = 2 * n * n
submitted vertices = triangles * 3
bytes = submitted vertices * vertex_size

64 byte single unlit unindexed sphere:
n = rings and slices of sphere mesh
  n   triangles   submitted vertices    *64 bytes   
---------------------------------------------------
| 22 |       968 |              2,904 |    185,856 | <- visible
| 23 |     1,058 |              3,174 |    203,136 | <- flycast just stops drawing around here
| 24 |     1,152 |              3,456 |    221,184 | <- no geometry shows up
| 45 |     4,050 |             12,150 |    777,600 | <- no geometry shows up
| 53 |     5,618 |             16,854 |  1,078,656 | <- flycast starts stuttering (e.g. audio playing in the background begins to clip and stutter and the whole flycast external frame updates stutters
| 55 |     6,050 |             18,150 |  1,161,600 | <- extreme stuttering


64 byte single lit unindexed sphere:
n = rings and slices of sphere mesh
  n   triangles   submitted vertices    *64 bytes   
---------------------------------------------------
|  6 |        72 |                216 |     13,824 | <- geometry visible no stuttering
|  8 |       128 |                384 |     24,576 | <- geometry visible begin to notice flycast stuttering
| 10 |       200 |                600 |     38,400 | <- geometry visible but extreme stuttering with flycast external app frame rate almost same with audio playback
```
### 64 byte vertex flycast video:

<video src="https://github.com/user-attachments/assets/38002db9-a4c3-4547-9d8c-cc7d923056dc" autoplay loop muted playsinline width="464" height="348"></video>


### 32 byte vertex flycast video:
<video src="https://github.com/user-attachments/assets/1f9de9d1-fccc-463f-aa45-73c5f903b9f2" autoplay loop muted playsinline width="464" height="348"></video>



