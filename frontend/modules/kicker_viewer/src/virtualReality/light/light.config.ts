import { WHITE } from "../../global/constants/colors"

export const LIGHT_DEFAULT_SETTINGS = {
    directional: {
        color: WHITE,
        intensity: 2,
        position: [5, 30, 10] as [number, number, number]
    },
    ambient: {
        color: WHITE,
        intensity: 0.8
    },
    shadow: {
        renderDistance: [0.1, 50],
        mapSize: 2048
    }
}

export type LightSettings = typeof LIGHT_DEFAULT_SETTINGS
