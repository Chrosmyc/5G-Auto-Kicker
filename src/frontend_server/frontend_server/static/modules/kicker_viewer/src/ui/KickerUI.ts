
import { Vector3 } from 'three';
import { VRManager } from '../virtualReality/VRManager';
import { CAMERA_POSITIONS } from '../virtualReality/camera/camera.config';
import htmlString from './KickerUI.html?raw'
import 'material-icons/iconfont/material-icons.css';
import { RosTopicMapping, RotateTopicName, TranslateTopicName } from '../global/types/ros';
import { RosClient } from '../ros/RosClient';
import { TeamName } from '../global/types/urdf';
import { ROS_PLAYER_NAMES } from '../global/constants/ros';

const LOADING_MSG = 'Loading ...'

export class KickerUI extends HTMLElement {

    private _vrManager: VRManager;
    private _rosClient: RosClient
    private topicMapping: RosTopicMapping

    /*
     *  HTML NODES 
     */
    private _toggle!: HTMLInputElement
    public shadowRoot: ShadowRoot

    constructor(vrManager: VRManager, rosClient: RosClient) {
        super()
        this.shadowRoot = this.attachShadow({ mode: 'open' })
        this._vrManager = vrManager
        this._rosClient = rosClient
        this.topicMapping = RosClient.createDefaultMapping()
    }

    connectedCallback() {

        this.shadowRoot!.innerHTML = htmlString
        this._toggle = this.shadowRoot.getElementById('toggle')! as HTMLInputElement


        document.addEventListener('click', event => {
            if (!this.contains(event.target as HTMLElement)) {
                this._toggle.checked = false;
            }
        })


        this.setupCameraButtons()
        this.setupMappingSelectElements()
    }


    setupCameraButtons() {
        const buttonIdTemplate = 'button-camera-jump' as const
        const positions = {
            'top': CAMERA_POSITIONS.above,
            'isometric': CAMERA_POSITIONS.isometric
        }


        for (const key in positions) {
            const button = this.shadowRoot.getElementById(`${buttonIdTemplate}-${key}`)
            const typedKey = key as keyof typeof positions
            const currentPosition = positions[typedKey]

            button?.addEventListener('click', () => {
                this._vrManager.resetControls()
                this._vrManager.cameraPosition = currentPosition
            })


            /**
             * this callback will be called everytime a user uses the orbit controls in the threejs scene
             * it checks if the camera is on one of the predefined positions
             */
            const controlChangeCallback = () => {
                const cameraPosVec = new Vector3().fromArray(this._vrManager.cameraPosition);
                const definedPosVec = new Vector3().fromArray(currentPosition);
                const distance = cameraPosVec.distanceTo(definedPosVec);

                if (distance <= 0.1) {
                    button?.classList.add('active');
                } else {
                    button?.classList.remove('active');
                }
            }

            controlChangeCallback() // run initial
            this._vrManager.addControlEventListener('change', controlChangeCallback)
        }
    }

    async setupMappingSelectElements() {
        const availableTopicPromise = this._rosClient.fetchAllTopics()

        const radioForm = this.shadowRoot.getElementById('team-radio-form')! as HTMLFormElement
        let currentSelectedTeam: TeamName = (radioForm.querySelector("input:checked") as HTMLInputElement).value as TeamName ?? 'Rot'



        /*
         *  this event listener loads the topic mapping into the select elements, when a new team is being selected
         */
        radioForm.addEventListener('change', (e) => {
            const teamRadioButton = e.target as HTMLInputElement

            currentSelectedTeam = teamRadioButton.value as TeamName
            ROS_PLAYER_NAMES.forEach(playerName => {


                const rotationSelect = this.shadowRoot.getElementById(`${playerName}-rot-select`)! as HTMLSelectElement;
                const translationSelect = this.shadowRoot.getElementById(`${playerName}-lat-select`)! as HTMLSelectElement;


                //switching the values to the saved values of that team
                rotationSelect.value = this.topicMapping[currentSelectedTeam][playerName].rotateJoint
                translationSelect.value = this.topicMapping[currentSelectedTeam][playerName].translateJoint
            })
        })


        ROS_PLAYER_NAMES.forEach(async playerName => {
            const rotationSelect = this.shadowRoot.getElementById(`${playerName}-rot-select`)! as HTMLSelectElement;
            const translationSelect = this.shadowRoot.getElementById(`${playerName}-lat-select`)! as HTMLSelectElement;

            const loadingOptionRotate = document.createElement('option')

            loadingOptionRotate.value =  LOADING_MSG
            loadingOptionRotate.text =  LOADING_MSG

            const loadingOptionTranslate = loadingOptionRotate.cloneNode(true)

            
            rotationSelect?.appendChild(loadingOptionRotate)
            translationSelect?.appendChild(loadingOptionTranslate)

            rotationSelect.value = LOADING_MSG
            translationSelect.value = LOADING_MSG

            const availableTopics = await availableTopicPromise;

            //adding all topic names to the selects
            availableTopics.sort().forEach(topicString => {
                const option = document.createElement('option')
                option.value = topicString
                option.text = topicString

                rotationSelect?.appendChild(option.cloneNode(true))
                translationSelect?.appendChild(option)
            })

            //setting default values
            const rotationTopicName = this.topicMapping[currentSelectedTeam][playerName].rotateJoint
            const translationTopicName =  this.topicMapping[currentSelectedTeam][playerName].translateJoint
            
            if(availableTopics.includes(rotationTopicName)) rotationSelect.value = rotationTopicName
            if(availableTopics.includes(translationTopicName)) translationSelect.value = translationTopicName

            rotationSelect.addEventListener('change', e => {
                this.topicMapping[currentSelectedTeam][playerName].rotateJoint = (e.target as EventTarget & { value: string }).value as RotateTopicName
                this._rosClient.loadNewMapping(this.topicMapping)
            })
            translationSelect.addEventListener('change', e => {
                this.topicMapping[currentSelectedTeam][playerName].translateJoint = (e.target as EventTarget & { value: string }).value as TranslateTopicName
                this._rosClient.loadNewMapping(this.topicMapping)
            })

            rotationSelect?.removeChild(loadingOptionRotate)
            translationSelect?.removeChild(loadingOptionTranslate)
        })
    }

}

window.customElements.define('ui-control', KickerUI)




