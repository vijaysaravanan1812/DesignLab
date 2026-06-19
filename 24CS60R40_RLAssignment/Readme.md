=====================================================================================================================
---------------------------------------------------------------------------------------------------------------------
Reinforcement Learning Grid Environment
---------------------------------------------------------------------------------------------------------------------
=====================================================================================================================
This project implements a reinforcement learning agent that learns to navigate and clean dirt patches in a grid-world 
environment. The agent uses Q-Learning and Deep Q-Learning (DQN) to optimize its policy.

=====================================================================================================================
---------------------------------------------------------------------------------------------------------------------
Table of Contents
---------------------------------------------------------------------------------------------------------------------
=====================================================================================================================

1. Project Description
2. Key Features
3. Prerequisites
4. Installation
5. How to Run
6. File Descriptions
7. Visualization

=====================================================================================================================
1. Project Description
=====================================================================================================================

The project simulates a grid environment where an agent navigates through obstacles to clean dirt patches. The goal 
is to train the agent using reinforcement learning techniques to minimize movement while maximizing efficiency in 
cleaning.

=====================================================================================================================
2. Key Features
=====================================================================================================================
Customizable grid sizes and environments.
Q-Learning and DQN implementations.
Visualization of agent actions and rewards.
Hyperparameter tuning for optimization.

=====================================================================================================================
3. Prerequisites
=====================================================================================================================
Ensure you have the following installed:
1. Python 3.8 or higher
2. numpy
3. torch
4. matplotlib
5. ffmpeg (for video rendering)

=====================================================================================================================
4. Installation
=====================================================================================================================

------------------------------
pip install -r requirements.txt
------------------------------


=====================================================================================================================
5. How to Run
=====================================================================================================================

1. Running Q-Learning
To run the Q-Learning implementation:
------------------------------
python3 24CS60R40_QL.py
------------------------------

2. Running Deep Q-Learning (DQN)
To run the DQN implementation:
------------------------------
python3 24CS60R40_DQN.py
------------------------------

3. Generating Videos of Agent's Actions
After running the scripts, generate videos from rendered images:

------------------------------
python3 animation.py
------------------------------

=====================================================================================================================
6. File Descriptions
=====================================================================================================================
Main Files
24CS60R40_QL.py: Implements Q-Learning for the grid environment.
24CS60R40_DQN.py: Implements Deep Q-Learning with a neural network.
animation.py: Combines rendered images into videos using FFmpeg.

Supporting Files

renders/: Directory where rendered images are saved during training.
requirements.txt: Lists all Python dependencies.

=====================================================================================================================
7. Visualization
=====================================================================================================================
The training process generates visualizations of the agent's actions in the grid. Images are saved in the renders/ 
directory, and videos are generated using FFmpeg.

