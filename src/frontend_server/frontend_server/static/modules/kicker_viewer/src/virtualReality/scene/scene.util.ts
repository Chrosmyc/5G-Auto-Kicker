import { Color, ColorRepresentation, Scene } from "three";
import { supplement } from "../../global/utility/util";
import { SCENE_DEFAULT_CONFIG } from "./scene.config";

type SceneConfig = {
    bgColor: ColorRepresentation
}


export function buildScene(settings?: Partial<SceneConfig>) {
    const { bgColor } = supplement(settings, SCENE_DEFAULT_CONFIG.scene)
    const scene = new Scene()
    scene.background = new Color(bgColor);
    return scene
}