import { CameraSettings, ControlSettings } from "../../virtualReality/camera/camera.config";
import { LightSettings } from "../../virtualReality/light/light.config";
import { FloorConfig as FloorSettings, SceneConfig as SceneSettings } from "../../virtualReality/scene/scene.config";
import { JointName } from "./urdf";

export type VrConfig = {
    light: Partial<LightSettings>
    scene: Partial<SceneSettings & FloorSettings>
    controls: Partial<ControlSettings>
    floor: Partial<FloorSettings>
    camera: Partial<CameraSettings>
}


export type RosUrdfMap = {
    [k in JointName]: string
}