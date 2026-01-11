import { IVORY, SKYBLUE } from "../../global/constants/colors";

export const SCENE_DEFAULT_CONFIG = {
    floor: {
        color: IVORY,
        size : [50,50]
    },
    scene: {
        bgColor: SKYBLUE,
    }
} 

export type SceneConfig = typeof SCENE_DEFAULT_CONFIG.scene
export type FloorConfig = typeof SCENE_DEFAULT_CONFIG.floor