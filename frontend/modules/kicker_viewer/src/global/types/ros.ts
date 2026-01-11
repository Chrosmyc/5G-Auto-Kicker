import { Topic } from "roslib"
import { ROS_PLAYER_NAMES, TopicPrefix, TopicSuffix } from "../constants/ros"
import { TeamName } from "./urdf"



export type RosPlayer = typeof ROS_PLAYER_NAMES[number]


export enum RosDataType {
    FLOAT64 = 'std_msgs/Float64'
}

export type RosMessage<T> = {
    data: T
}



export type RotateTopicName = `${TopicPrefix.DEFAULT}${RosPlayer}${typeof TopicSuffix.ROTATION}`
export type TranslateTopicName = `${TopicPrefix.DEFAULT}${RosPlayer}${typeof TopicSuffix.TRANSLATION}`
export type TopicName = RotateTopicName | TranslateTopicName




export type PlayerTopicNames<T extends RosPlayer> = {
    playerName: T
    rotate: `/${T}${typeof TopicSuffix.ROTATION}`,
    translate: `/${T}${typeof TopicSuffix.TRANSLATION}`
}


export type RosTopicMapping = {
    [k_team in TeamName]: {
        [k_player in RosPlayer]: {
            rotateJoint: RotateTopicName,
            translateJoint: TranslateTopicName
        }
    }
}

export type RosListeners = {
    [k_team in TeamName]: {
        [k_player in RosPlayer]: { rotate: Topic, translate: Topic }
    }
}

