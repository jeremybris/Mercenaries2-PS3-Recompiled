# The game's own SPU job system
Read in the code, except where it says "seen in a run".

- Start: the function at B78910 makes a SPURS instance and adds one workload per SPU with `cellSpursAddWorkload` (B78C38). The policy module is the image at F43980 (1840h bytes); a table at 1E86E30 can name another one for a slot, EA8D80 (1AA0h) is the second image of that kind.
- Both run at A00 in local store. Setup at 1028: reads the job queue by DMA, up to 4 jobs in flight (load code, load data, run, store).
- A job's code goes to 3000 and is started with a call to its first word (B60/DD8..E2C of F43980). Words at 2FE0 and 2FF0 hold the hook of the job that is loaded and the DMA tags in use.
- 26 images are linked at 3000. Proof for each: its start code names the end of the image; that address minus the image's size is 3000 (rounded up to 16).
- Two Havok images (E87200, EAA880) are linked at 4000: same proof, and two branch hints each. The code at 1040F8..104200 (reads the cells FB6E48/FB6E50) writes address and size of both into records of 20h bytes for the job system. Seen in the run `mission`: the first one (16_module_E9A880) stands at 4000 while a job stands at 3000. The second one was not seen yet.
- `images.txt` holds place, entry and SHA-1 of all 30; the kit's `spu_programs.py --images` refuses a line that does not fit.
