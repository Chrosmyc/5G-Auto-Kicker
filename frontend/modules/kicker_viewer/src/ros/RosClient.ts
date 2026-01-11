import { Ros, Topic } from 'roslib'
import { ModelControl } from '../control/ModelControl'
import { RosPlayer, RosMessage, RosTopicMapping,  RosDataType, RosListeners } from '../global/types/ros'
import { convertTopicToRodName } from './utility'
import { TeamName } from '../global/types/urdf'
import { ROS_PLAYER_NAMES, TopicSuffix } from '../global/constants/ros'
import { TEAM_NAMES } from '../global/constants/urdf'




/**
 * @class RosClient
 * Represents a client for ROS (Robot Operating System) communication.
 */
export class RosClient {
    /**
    * @private
    * @type {ListenersDict}
    * Dictionary of listeners for each team and player.
    */
    private _listeners!: RosListeners
    /**
    * @private
    * @type {Ros}
    * The ROS client instance.
    */
    private _client: Ros
    /**
    * @private
    * @type {ModelControl}
    * Instance of ModelControl for controlling the model.
    */
    private _conrtols: ModelControl

    /**
    * @private
    * @type {RosTopicMapping}
    * Mapping of ROS topics to model joints.
    */
    private _rosTopicMap: RosTopicMapping

    private _topics: Array<string> | undefined

    /**
    * Constructs a new RosClient instance.
    * @param {string} serverURL - The WebSocket URL to connect to the ROS server.
    * @param {ModelControl} controls - The controls instance for the model.
    * @param {RosTopicMapping} [rosTopicMap={}] - Initial mapping of ROS topics to model joints.
    */
    constructor(serverURL: string, controls: ModelControl, rosTopicMap = {} as RosTopicMapping) {


        this._client = new Ros({
            url: serverURL
        })
        this._conrtols = controls
        this._rosTopicMap = rosTopicMap


        if (Object.keys(this._rosTopicMap).length === 0) {
            this._rosTopicMap = RosClient.createDefaultMapping()
        }
        this._setupListenersDictionary()

    }

    /**
     * Subscribes to the ros Topics, related to the Kicker movement
     */
    async subscribe() {

        if(!this._topics) await this.fetchAllTopics(true);

        Object.keys(this._listeners).forEach(untypedTeamName => {
            const teamName = untypedTeamName as TeamName

            Object.keys(this._listeners[teamName]).forEach(untypedPlayerName => {

                const playerName = untypedPlayerName as RosPlayer
                const rotateTopicName = this._listeners[teamName][playerName].rotate.name 
                const translateTopicName = this._listeners[teamName][playerName].translate.name 

                if(this._topics?.includes(rotateTopicName) ){

                    this._listeners[teamName][playerName].rotate.subscribe(msg => {
                        this._conrtols.teams[teamName].players[convertTopicToRodName(playerName)].rotateTo((msg as RosMessage<number>).data)
                    })
                }


                if(this._topics?.includes(translateTopicName) ){
                    this._listeners[teamName][playerName].translate.subscribe(msg => {
                        this._conrtols.teams[teamName].players[convertTopicToRodName(playerName)].translateTo((msg as RosMessage<number>).data)
                    })
                }
            })
        })
    }

    /**
    * Unsubscribes from all ROS topics.
    */
    unsubscribe() {
        Object.keys(this._listeners).forEach(untypedTeamName => {
            const teamName = untypedTeamName as TeamName

            Object.keys(this._listeners[teamName]).forEach(untypedPlayerName => {
                const playerName = untypedPlayerName as RosPlayer

                this._listeners[teamName][playerName].rotate.unsubscribe()
                this._listeners[teamName][playerName].translate.unsubscribe()
            })
        })
    }

    /**
     * Loads a new mapping of ROS topics to model joints.
     * @param mapping @param {RosTopicMapping} mapping - The new topic mapping to load.
     */
    loadNewMapping(mapping: RosTopicMapping) {
        this.unsubscribe()
        this._rosTopicMap = mapping
        this._setupListenersDictionary()
        this.subscribe()
    }

    async fetchAllTopics(refetch : boolean = false) {

        // return cached value
        if(this._topics && !refetch){
            return new Promise<Array<string>>(resolve => resolve(this._topics!))
        }

        return new Promise<Array<string>>((resolve, reject) => {
            this._client.getTopics((result) => {
                this._topics = result.topics
                resolve(result.topics);
            }, (error) => {
                reject(error);
            });
        });
    }

    /**
     * Creates a default instance of the `RosTopicName` type.
     * @returns A default map for mapping all topics to a joint.
     */
    static createDefaultMapping() {
        const topicMap = {} as RosTopicMapping
        TEAM_NAMES.forEach(teamName => {
            let playerObj = {} as RosTopicMapping[TeamName]
            ROS_PLAYER_NAMES.forEach(playerName => {
                playerObj[playerName] = {
                    rotateJoint: `/${playerName}${TopicSuffix.ROTATION}`,
                    translateJoint: `/${playerName}${TopicSuffix.TRANSLATION}`
                }
            })
            topicMap[teamName] = playerObj
        })
        return topicMap
    }

    /**
     * Initializes the `_listeners` property by creating a new ROS Topic for each player's rotation and translation.
     * It dynamically constructs a dictionary that holds the ROS Topic instances for all team and player combinations.
     * The dictionary is indexed first by the team name and then by the player name.
     * For each player within a team, it creates two ROS Topic instances: one for 'rotate' and one for 'translate' actions.
     * These topics are later used to subscribe to ROS messages to handle player movements on the field.
     * @private
     */
    private _setupListenersDictionary() {
        // creating the listeners dict dynamically
        this._listeners = {} as RosListeners
        // looping over every team first
        Object.keys(this._rosTopicMap).forEach(teamName => {
            const typedTeamName = teamName as TeamName
            const playerObj = {} as RosListeners[TeamName]

            // looping over every player name
            Object.keys(this._rosTopicMap[typedTeamName]).forEach(playerName => {
                const typedPlayerName = playerName as RosPlayer
                playerObj[typedPlayerName] = {
                    rotate: new Topic({
                        ros: this._client,
                        name: this._rosTopicMap[typedTeamName][typedPlayerName].rotateJoint,
                        messageType: RosDataType.FLOAT64
                    }),
                    translate: new Topic({
                        ros: this._client,
                        name: this._rosTopicMap[typedTeamName][typedPlayerName].translateJoint,
                        messageType: RosDataType.FLOAT64
                    })
                } as RosListeners[TeamName][RosPlayer]
            })

            this._listeners[typedTeamName] = playerObj
        })
    }
}
