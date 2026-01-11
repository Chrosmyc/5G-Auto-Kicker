import {
    LoadingManager,
} from "three"
import URDFLoader, { URDFRobot } from "urdf-loader"
import { VRManager } from "./virtualReality/VRManager"
import { ModelControl } from "./control/ModelControl"
import { VrConfig } from "./global/types/config.types"
import { RosClient } from "./ros/RosClient"
import { CAMERA_POSITIONS } from "./virtualReality/camera/camera.config"
import './ui/KickerUI.ts'
import { KickerUI } from "./ui/KickerUI"



type URDFPaths = {
    folder: string
    file: string,
}

class KickerViewer {
    /*
     * ATTRIBUTES 
     */
    private _modelPaths: URDFPaths
    private _loadingManager: LoadingManager
    private _vrManager: VRManager
    private _controls: ModelControl | undefined
    private _ros: RosClient | undefined
    private _rosbridgeServerURL: string

    private _container: HTMLDivElement


    constructor(paths: URDFPaths, rosbridgeServerURL: string, settings?: Partial<VrConfig>) {
        this._modelPaths = paths
        this._loadingManager = new LoadingManager()
        this._vrManager = new VRManager(settings)
        this._rosbridgeServerURL = rosbridgeServerURL


        this._container = document.createElement('div')
        this._container.style.position = 'relative'
        this._container.style.height = '100%'
        this._container.style.width = '100%'

    }

    /*
    * PUBLIC
    */

    //getters
    get domElement() { return this._container }

    //funcs
    async setupKicker() {

        // setup virtual reality
        const kicker = await this.loadModelFromFile()
        this._vrManager.insertToScene(kicker)
        this._vrManager.addShadowTo(kicker)
        this._vrManager.rotate(kicker, 'x', -90)
        this._vrManager.rotate(kicker, 'z', 90)
        this._vrManager.center(kicker)


        // setup joint movement
        this._controls = new ModelControl(kicker)
        this._ros = new RosClient(this._rosbridgeServerURL, this._controls)
        this._ros.subscribe()


        const ui = new KickerUI(this._vrManager, this._ros)
        this._container.appendChild(this._vrManager.domElement)
        this._container.appendChild(ui)
    }

    animate() {
        this._vrManager.animate()
    }



    /*
    *  PRIVATE
    */


    private async loadModelFromFile() {
        const loader = new URDFLoader(this._loadingManager)
        loader.packages = {
            Kicker_URDF: this._modelPaths.folder
        };

        const robot = await new Promise<URDFRobot>((resolve, reject) => {
            loader.load(
                this._modelPaths.file,
                robot => {
                    resolve(robot)
                },
                undefined,
                error => reject(error)
            )
        })
        return new Promise<URDFRobot>((resolve, reject) => {
            this._loadingManager.onLoad = () => resolve(robot)
            this._loadingManager.onError = (err) => reject(err)
        })
    }

    /**
     * Predefined Vectors that can be used to position the camera on the first render
     */
    static cameraStartPositions: Record<string, readonly [number, number, number]> = CAMERA_POSITIONS







}


export { KickerViewer }
