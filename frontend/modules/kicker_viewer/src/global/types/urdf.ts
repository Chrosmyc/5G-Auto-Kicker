import { TEAM_NAMES, ROD_NAMES, JOINT_TYPES } from "../constants/urdf"

export type TeamName = typeof TEAM_NAMES[number]
export type RodName = typeof ROD_NAMES[number]
export type JointType = typeof JOINT_TYPES[number]
export type JointName = `${JointType}_${RodName}_${TeamName}`



