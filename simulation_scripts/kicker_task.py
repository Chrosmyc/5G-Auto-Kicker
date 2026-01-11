from omni.isaac.core.scenes.scene import Scene
from omni.isaac.core.objects import DynamicSphere
from omni.isaac.core.utils.stage import add_reference_to_stage, print_stage_prim_paths
from omni.isaac.core.prims import RigidPrimView
from omni.isaac.core.articulations import ArticulationView
from omni.isaac.core.utils.prims import get_prim_at_path
from omni.isaac.core.utils.viewports import set_camera_view

from omniisaacgymenvs.tasks.base.rl_task import RLTask

from pxr import Gf
import omni.usd
from pxr import PhysxSchema, UsdPhysics, Usd, UsdGeom

from gymnasium import spaces
import numpy as np
import torch
import math
import random

from utilities.custom_runner import CustomRunner as Runner

import socket
import json
import time

ip = '127.0.0.1'
port = 9999

class KickerTask(RLTask):
    def __init__(self, name, sim_config, env, offset=None) -> None:
        self.update_config(sim_config)
        self._max_episode_length = 500

        self.socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

        # values used for defining RL buffers
        self._num_observations = 34
        self._num_actions = 8

        # trigger __init__ of parent class
        RLTask.__init__(self, name=name, env=env, offset=offset)

        self.num_opponents = self._task_cfg["env"].get("num_opponents", 1)
        self.opponent_obs_ranges = [
            i * self._num_envs // self.num_opponents for
            i in range(self.num_opponents + 1)
        ]

        #TODO: Figure out device, physx device situation
        self.agents = None
        self.inv_obs_buf = self.obs_buf.clone().to('cuda')

    def create_agent(self, config) -> None:
        r = Runner()
        r.load(config)

        r.params["opponent"] = True

        self.agents = [r.create_player() for _ in range(self.num_opponents)]
        if config['params']['load_checkpoint']:
            for agent in self.agents:
                agent.restore(config['params']['load_path'])

    def update(self, actions):
        op_actions = tuple([
            torch.atleast_2d(
                self.agents[i].get_action(
                    {"obs": self.inv_obs_buf[
                        self.opponent_obs_ranges[i]:self.opponent_obs_ranges[i + 1],
                        ...
                    ]}
                ).detach()
            )
            for i in range(self.num_opponents)
        ])
        return torch.cat((actions, torch.cat(op_actions, 0)), 1)

    def update_config(self, sim_config):
         # extract task config from main config dictionary
        self._sim_config = sim_config
        self._cfg = sim_config.config
        self._task_cfg = sim_config.task_config

        self._num_envs = self._task_cfg["env"]["numEnvs"]
        self._env_spacing = self._task_cfg["env"]["envSpacing"]
        self._kicker_positions = torch.tensor([0.0, 0.0, 0.0])

        self._reset_dist = self._task_cfg["env"]["resetDist"]
        self._max_push_effort = 1#self._task_cfg["env"]["maxEffort"]

    def set_up_scene(self, scene: Scene) -> None:
        usd_path = '/home/andre/5G-Auto-Kicker/kicker2.usd'

        self.reference = add_reference_to_stage(usd_path=usd_path, prim_path=self.default_zero_env_path + "/Kicker")
        self._sim_config.apply_articulation_settings(
            "Kicker", self.reference, self._sim_config.parse_actor_config("Kicker")
        )
        super().set_up_scene(scene)

        self._kickers = ArticulationView(prim_paths_expr="/World/envs/.*/Kicker", name="kickers_view")
        self._balls = RigidPrimView(prim_paths_expr="/World/envs/.*/Kicker/ball", name="balls_view")
        self._goals_og = RigidPrimView(prim_paths_expr="/World/envs/.*/Kicker/goal_og", name="goals_og_view")
        self._goals_bl = RigidPrimView(prim_paths_expr="/World/envs/.*/Kicker/goal_bl", name="goals_bl_view")
        
        scene.add(self._kickers)
        scene.add(self._balls)
        scene.add(self._goals_og)
        scene.add(self._goals_bl)

        self.set_initial_camera_params()

        #physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(get_prim_at_path('/physicsScene'))
        #physxSceneAPI.CreateEnableCCDAttr().Set(True)

    def set_initial_camera_params(self, camera_position=[0, 0, 2], camera_target=[0, 0, 0]):
        set_camera_view(eye=camera_position, target=camera_target, camera_prim_path="/OmniverseKit_Persp")

    def post_reset(self) -> None:       
        self.prismatic_mid_og = self._kickers.get_dof_index("prismatic_mid_og")
        self.revolute_mid_og = self._kickers.get_dof_index("revolute_mid_og")
        self.prismatic_mid_bl = self._kickers.get_dof_index("prismatic_mid_bl")
        self.revolute_mid_bl = self._kickers.get_dof_index("revolute_mid_bl")
        
        self.prismatic_att_og = self._kickers.get_dof_index("prismatic_att_og")
        self.revolute_att_og = self._kickers.get_dof_index("revolute_att_og")
        self.prismatic_att_bl = self._kickers.get_dof_index("prismatic_att_bl")
        self.revolute_att_bl = self._kickers.get_dof_index("revolute_att_bl")

        self.prismatic_def_og = self._kickers.get_dof_index("prismatic_def_og")
        self.revolute_def_og = self._kickers.get_dof_index("revolute_def_og")
        self.prismatic_def_bl = self._kickers.get_dof_index("prismatic_def_bl")
        self.revolute_def_bl = self._kickers.get_dof_index("revolute_def_bl")

        self.prismatic_keep_og = self._kickers.get_dof_index("prismatic_keep_og")
        self.revolute_keep_og = self._kickers.get_dof_index("revolute_keep_og")
        self.prismatic_keep_bl = self._kickers.get_dof_index("prismatic_keep_bl")
        self.revolute_keep_bl = self._kickers.get_dof_index("revolute_keep_bl")

        self.active_dofs = [
            self.prismatic_mid_og, self.revolute_mid_og,
            self.prismatic_mid_bl, self.revolute_mid_bl,
            self.prismatic_att_og, self.revolute_att_og,
            self.prismatic_att_bl, self.revolute_att_bl,
            self.prismatic_def_og, self.revolute_def_og,
            self.prismatic_def_bl, self.revolute_def_bl,
            self.prismatic_keep_og, self.revolute_keep_og,
            self.prismatic_keep_bl, self.revolute_keep_bl,
        ]

        self.og_pos_indices = [
            self.prismatic_att_og, self.revolute_att_og,
            self.prismatic_mid_og, self.revolute_mid_og, 
            self.prismatic_def_og, self.revolute_def_og,
            self.prismatic_keep_og, self.revolute_keep_og   
        ]
        self.bl_pos_indices = [
            self.prismatic_att_bl, self.revolute_att_bl,
            self.prismatic_mid_bl, self.revolute_mid_bl, 
            self.prismatic_def_bl, self.revolute_def_bl,
            self.prismatic_keep_bl, self.revolute_keep_bl   
        ]

        limits = self._kickers.get_dof_limits().clone().to(device=self._device)
        
        self.robot_lower_limit = limits[0, :, 0]
        self.robot_upper_limit = limits[0, :, 1]

        print("min keep lat", self.robot_lower_limit[self.prismatic_keep_og])
        print("max keep lat", self.robot_upper_limit[self.prismatic_keep_og])
        print("min keep lat", self.robot_lower_limit[self.revolute_keep_og])
        print("max keep lat", self.robot_upper_limit[self.revolute_keep_og])

        print("min def lat", self.robot_lower_limit[self.prismatic_def_og])
        print("max def lat", self.robot_upper_limit[self.prismatic_def_og])
        print("min def lat", self.robot_lower_limit[self.revolute_def_og])
        print("max def lat", self.robot_upper_limit[self.revolute_def_og])

        print("current", self._kickers.get_joint_positions()[:, self.prismatic_keep_og])

        self.dof_range = limits[..., 1] - limits[..., 0]
        self.dof_offset = (limits[..., 1] - limits[..., 0]) / 2 + limits[..., 0]

        indices = torch.arange(self._kickers.count, dtype=torch.int64, device=self._device)
        self.reset_idx(indices)
        self.start_time = time.time()

    def reset(self):
        if self.agents is None:
            self.create_agent(self._cfg['train'])
        super().reset()
    
    def reset_idx(self, env_ids=None) -> None:
        if env_ids is None:
            env_ids = torch.arange(self.num_envs, device=self._device)
        num_resets = len(env_ids)
        indices = env_ids.to(dtype=torch.int32)

        randomized_ball_positions = torch.zeros((num_resets, 3), device=self._device)
        randomized_ball_positions[:, 0] = (-0.525 - 0.525)*torch.rand(num_resets, device=self._device)+0.525
        randomized_ball_positions[:, 1] = 0.8
        randomized_ball_positions[:, 2] = (-0.33 - 0.33)*torch.rand(num_resets, device=self._device)+0.33
        self._balls.set_local_poses(translations=randomized_ball_positions, orientations=None, indices=indices)

        randomized_ball_velocities = (-1 - 1)*torch.rand((num_resets, 6), device=self._device)+1
        randomized_ball_velocities[:, 1] = 0
        randomized_ball_velocities[:, 3:] = 0
        self._balls.set_velocities(randomized_ball_velocities, indices=indices)
        
        self.reset_buf[env_ids] = 0
        self.progress_buf[env_ids] = 0


    def pre_physics_step(self, actions) -> None:
        print("FPS: ", 1.0 / (time.time() - self.start_time))
        self.start_time = time.time()

        if not self.world.is_playing():
            return

        reset_env_ids = self.reset_buf.nonzero(as_tuple=False).squeeze(-1)
        if len(reset_env_ids) > 0:
            self.reset_idx(reset_env_ids)

        self.actions = actions.clone().to(self.device)
        targets = self.actions * self.dof_range[:, self.active_dofs]/2 + self.dof_offset[:, self.active_dofs]
        targets = torch.clamp(
            targets, self.robot_lower_limit[self.active_dofs], self.robot_upper_limit[self.active_dofs]
        )
        self._kickers.set_joint_position_targets(targets, joint_indices=self.active_dofs)

        pos = self._kickers.get_joint_positions()[:, self.prismatic_keep_og]
        pos2 = self._kickers.get_joint_positions()[:, self.revolute_keep_og]
        pos3 = self._kickers.get_joint_positions()[:, self.prismatic_def_og]
        pos4 = self._kickers.get_joint_positions()[:, self.revolute_def_og]
        dict = {
            "keeper_lat_pos": pos.item(),
            "keeper_rot_pos": pos2.item(),
            "def_lat_pos": pos3.item(),
            "def_rot_pos": pos4.item()
                }
        self.socket.sendto(json.dumps(dict).encode("utf-8"), (ip, port))
    
    def get_observations(self):        
        dof_pos = self._kickers.get_joint_positions(clone=False)
        dof_vel = self._kickers.get_joint_velocities(clone=False)

        og_pos = dof_pos[:, self.og_pos_indices]
        og_vel = dof_vel[:, self.og_pos_indices]
        bl_pos = dof_pos[:, self.bl_pos_indices]
        bl_vel = dof_vel[:, self.bl_pos_indices]

        self.obs_buf[:, 0:8] = og_pos
        self.obs_buf[:, 8:16] = og_vel
        self.obs_buf[:, 16:24] = bl_pos
        self.obs_buf[:, 24:32] = bl_vel

        self.inv_obs_buf[:, 0:8] = bl_pos
        self.inv_obs_buf[:, 8:16] = bl_vel
        self.inv_obs_buf[:, 16:24] = og_pos
        self.inv_obs_buf[:, 24:32] = og_vel

        ball_pos = self._balls.get_local_poses()[0]
        self.obs_buf[:, 32] = ball_pos[:, 0]
        self.obs_buf[:, 33] = ball_pos[:, 2]

        self.inv_obs_buf[:, 32] = -ball_pos[:, 0]
        self.inv_obs_buf[:, 33] = -ball_pos[:, 2]

        #TODO: Invert observations, fix device
        self.inv_obs_buf = self.obs_buf.clone().to("cuda")
        observations = {self._kickers.name: {"obs_buf": self.obs_buf}}
        return observations

    def calculate_metrics(self) -> None:
        ball_bl_distance, ball_og_distances = self.get_ball_goal_distances()
        ones = torch.ones(self.num_envs).to(self.device)
        self.rew_buf[:] = torch.div(ones, ball_bl_distance) - torch.div(ones, ball_og_distances) - 0.0001*torch.sum(torch.abs(self._kickers.get_joint_velocities(clone=False)), dim=1)

    def is_done(self) -> None:
        #ball_dist = self.get_ball_distances()
        ball_velocities = self._balls.get_linear_velocities().norm(dim=1)
        resets = torch.where(ball_velocities < 0.001, 1, 0)
        #print("speed :", resets)

        ball_bl_distances, ball_og_distances = self.get_ball_goal_distances()
        resets = torch.where(ball_og_distances < 0.09, 1, resets)
        resets = torch.where(ball_bl_distances < 0.09, 1, resets)
        #print("goal :", resets)

        ball_pos = self._balls.get_local_poses()[0]
        #print("pos: ", ball_pos)
        resets = torch.where(ball_pos[:, 0] < -0.6, 1, resets)
        resets = torch.where(ball_pos[:, 0] > 0.6, 1, resets)
        resets = torch.where(ball_pos[:, 1] < 0.7, 1, resets)
        resets = torch.where(ball_pos[:, 1] > 1.5, 1, resets)
        resets = torch.where(ball_pos[:, 2] < -0.35, 1, resets)
        resets = torch.where(ball_pos[:, 2] > 0.35, 1, resets)
        #print("outside :", resets)
        if resets[0]:
            print("break")

        self.reset_buf[:] = resets

    ### Helper fuctions
    def get_ball_goal_distances(self):
        ball_pos = self._balls.get_local_poses()[0]
        goal_og_pos = self._goals_og.get_local_poses()[0]
        goal_bl_pos = self._goals_bl.get_local_poses()[0]
        ball_og_distances = (ball_pos-goal_og_pos).norm(dim=1)
        ball_bl_distances = (ball_pos-goal_bl_pos).norm(dim=1)
        return ball_og_distances, ball_bl_distances