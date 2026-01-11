import { RotateTopicName, TranslateTopicName } from "../types/ros"

export const ROS_PLAYER_NAMES = [
    'goalkeeper',
    'defense',
    'midfield',
    'attack'
] as const

export enum TopicSuffix {
    ROTATION = '_rotation',
    TRANSLATION = '_lateral_position'
}
export enum TopicPrefix {
    DEFAULT = '/'
    // TEAM_RED = '/red/' NOT_IMPLEMENTED_YET
    // TEAM_BLUE = '/blue/' NOT_IMPLEMENTED_YET
}

export const TOPIC_LIST: (RotateTopicName | TranslateTopicName)[] = ROS_PLAYER_NAMES.flatMap(playerName => {
    return [`${TopicPrefix.DEFAULT}${playerName}${TopicSuffix.ROTATION}` as RotateTopicName, `${TopicPrefix.DEFAULT}${playerName}${TopicSuffix.TRANSLATION}` as TranslateTopicName]
}) 