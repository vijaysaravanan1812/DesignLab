import numpy as np
import matplotlib
# matplotlib.use('TkAgg')  # Use GUI backend
import matplotlib
matplotlib.use('Agg')  # Use non-interactive backend
import os

import matplotlib.pyplot as plt
from matplotlib import colors
import time
import random

class Environment:
    def __init__(self, grid, start, goal, obstacles):
        self.grid = np.zeros(grid)
        self.start = start
        self.goal = goal
        self.obstacles = obstacles

        # Mark goal
        self.grid[goal] = 3
        # Mark obstacles
        for obs in obstacles:
            self.grid[obs] = 1

        self.reset()

    def reset(self):
        self.state = self.start
        return self.state

    def get_actions(self):
        return ['up', 'down', 'left', 'right']

    def step(self, action):
        r, c = self.state
        if action == 'up':
            r -= 1
        elif action == 'down':
            r += 1
        elif action == 'left':
            c -= 1
        elif action == 'right':
            c += 1

        next_state = (r, c)

        # Boundary and obstacle check
        if r < 0 or r >= self.grid.shape[0] or c < 0 or c >= self.grid.shape[1]:
            return self.state, -1, False
        if self.grid[next_state] == 1:
            return self.state, -1, False

        self.state = next_state

        if self.state == self.goal:
            return self.state, 10, True
        return self.state, -0.1, False
 
    def render(self, episode, step, action, reward):
        display_grid = np.copy(self.grid)
        r, c = self.state
        display_grid[r][c] = 4  # Agent

        cmap = colors.ListedColormap(['white', 'black', 'green', 'red', 'blue'])
        bounds = [0, 1, 2, 3, 4, 5]
        norm = colors.BoundaryNorm(bounds, cmap.N)

        fig, ax = plt.subplots(figsize=(5, 5))
        ax.imshow(display_grid, cmap=cmap, norm=norm)

        ax.set_title(f"Ep {episode}, Step {step}, Act: {action}, Rwd: {reward:.1f}")
        plt.xticks([])
        plt.yticks([])
        plt.grid(False)

        # Save figure as image
        output_dir = "renders"
        os.makedirs(output_dir, exist_ok=True)
        filename = f"{output_dir}/ep{episode:02d}_step{step:03d}.png"
        plt.savefig(filename)
        plt.close()
# Q-Learning Agent
class QLearningAgent:
    def __init__(self, env, alpha=0.1, gamma=0.9, epsilon=0.1):
        self.env = env
        self.q_table = {}
        self.alpha = alpha
        self.gamma = gamma
        self.epsilon = epsilon

        for r in range(env.grid.shape[0]):
            for c in range(env.grid.shape[1]):
                self.q_table[(r, c)] = {a: 0.0 for a in env.get_actions()}

    def choose_action(self, state):
        if random.random() < self.epsilon:
            return random.choice(self.env.get_actions())
        return max(self.q_table[state], key=self.q_table[state].get)

    def update(self, state, action, reward, next_state):
        best_next = max(self.q_table[next_state].values())
        old_value = self.q_table[state][action]
        self.q_table[state][action] += self.alpha * (reward + self.gamma * best_next - old_value)

# Main Loop
if __name__ == "__main__":
    grid_size = (10, 10)
    start = (1, 0)
    goal = (9, 9)
    obstacles = [(1, 1), (2, 2), (3, 1),(8, 2), (9, 3), (4,5) , (6,5), (8,5)]

    env = Environment(grid_size, start, goal, obstacles)
    agent = QLearningAgent(env)

    episodes = 100
    max_steps = 500

    for ep in range(1, episodes + 1):
        state = env.reset()
        total_reward = 0

        print(f"Episode {ep}")
        for step in range(1, max_steps + 1):
            action = agent.choose_action(state)
            next_state, reward, done = env.step(action)
            agent.update(state, action, reward, next_state)

            total_reward += reward
            env.render(ep, step, action, reward)

            state = next_state
            if done:
                print(f"Episode {ep} completed in {step} steps with total reward {total_reward:.2f}")
                break
