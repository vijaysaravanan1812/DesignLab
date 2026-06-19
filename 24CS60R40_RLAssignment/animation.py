
import os
import subprocess

base_dir = "renders"  

# Frame rate for the video
frame_rate = 24

# List to keep track of created videos
created_videos = []

# Loop through episodes (ep01 to ep100)
for episode_num in range(1, 101):  # From 1 to 100
    episode = f"ep{str(episode_num).zfill(2)}"  # Format as ep01, ep02, etc.
    input_pattern = os.path.join(base_dir, f"{episode}_step%03d.png")
    output_video = os.path.join(base_dir, f"{episode}.mp4")
    
    # Check if files exist for this episode
    if any(fname.startswith(episode) for fname in os.listdir(base_dir)):
        print(f"Creating video for {episode}...")
        
        # FFmpeg command
        command = [
            "ffmpeg",
            "-framerate", str(frame_rate),
            "-i", input_pattern,
            "-c:v", "libx264",
            "-pix_fmt", "yuv420p",
            output_video
        ]
        
  
        subprocess.run(command)
        created_videos.append(output_video)
    else:
        print(f"No files found for {episode}, skipping...")


if created_videos:
    print("Merging all videos...")
    

    with open("video_list.txt", "w") as f:
        for video in created_videos:
            f.write(f"file '{video}'\n")
    

    merged_output = "merged_video.mp4"
    merge_command = [
        "ffmpeg",
        "-f", "concat",
        "-safe", "0",
        "-i", "video_list.txt",
        "-c", "copy",
        merged_output
    ]
    subprocess.run(merge_command)
    print(f"All videos merged into {merged_output}")
    

    print("Creating smaller version...")
    resized_output = "merged_video_small.mp4"
    resize_command = [
        "ffmpeg",
        "-i", merged_output,
        "-vf", "scale=640:-1",  
        "-c:v", "libx264",
        "-crf", "23",
        "-preset", "medium",  
        resized_output
    ]
    subprocess.run(resize_command)
    print(f"Smaller version created as {resized_output}")
else:
    print("No videos were created, nothing to merge.")
