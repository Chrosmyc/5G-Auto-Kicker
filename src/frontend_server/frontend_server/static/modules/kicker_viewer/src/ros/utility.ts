import { RosPlayer } from "../global/types/ros"
import { RodName } from "../global/types/urdf"


type TopicNameToJointNameConversionMap = {
    [k in RosPlayer]: RodName
}
export function convertTopicToRodName(topicPlayerName: RosPlayer) {
    const conversionMap: TopicNameToJointNameConversionMap = {
        goalkeeper: 'Torwart',
        defense: 'Verteidiger',
        midfield: 'Mittelfeld',
        attack: 'Sturm'
    }
    return conversionMap[topicPlayerName]
}