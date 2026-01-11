import { PlaneGeometry, ShadowMaterial, MeshBasicMaterial, Mesh, FrontSide} from "three"
import { degToRad } from "three/src/math/MathUtils.js"
import { supplement } from "../../global/utility/util"
import { FloorConfig, SCENE_DEFAULT_CONFIG } from "./scene.config"



export function setupFloor(settings?: Partial<FloorConfig>) {
    const { color,size } = supplement(settings, SCENE_DEFAULT_CONFIG.floor)
    const plane = new PlaneGeometry(...size)
    const shadowMaterial = new ShadowMaterial({ side: FrontSide, opacity: 0.5 })
    const floorMaterial = new MeshBasicMaterial({ color: color, side: FrontSide })

    const shadowFloor = new Mesh(plane, shadowMaterial)
    const regularFloor = new Mesh(plane, floorMaterial)

    shadowFloor.receiveShadow = true
    shadowFloor.rotation.x = degToRad(-90)
    regularFloor.rotation.x = degToRad(-90)

    return [regularFloor, shadowFloor]
}