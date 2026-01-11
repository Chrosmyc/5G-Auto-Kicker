

export const CAMERA_DISTANCE = 2.5 as const

export const CAMERA_POSITIONS : Record<string,[number,number,number]> = {
    above: [0, CAMERA_DISTANCE, 0],
    front: [0, 1, CAMERA_DISTANCE],
    isometric: [2, 3, 2]
} as const

export const CAMERA_DEFAULT_SETTINGS = {
    camera: {
        fov: 45,
        renderDistance: [0.1, 45],
        position: CAMERA_POSITIONS.isometric,
        distance: CAMERA_DISTANCE
    },
    controls: {
        distance: CAMERA_DISTANCE,
        rotateSpeed: 0.6
    }
} as const

export type CameraSettings = typeof CAMERA_DEFAULT_SETTINGS['camera']
export type ControlSettings = typeof CAMERA_DEFAULT_SETTINGS['controls']