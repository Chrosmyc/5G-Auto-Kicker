import { AmbientLight, CameraHelper, DirectionalLight } from "three";
import { LIGHT_DEFAULT_SETTINGS, LightSettings } from "./light.config";
import { supplement } from "../../global/utility/util";



export function setupLighting(settings?: Partial<LightSettings>): [DirectionalLight, AmbientLight, CameraHelper] {


    const { directional, ambient, shadow } = supplement(settings, LIGHT_DEFAULT_SETTINGS)
    const [shadowNear, shadowFar] = shadow.renderDistance


    // directional light init
    const directionalLight = new DirectionalLight(
        directional?.color,
        directional?.intensity
    )

    const dirLightHelper = new CameraHelper(directionalLight.shadow.camera)
    directionalLight.castShadow = true;
    directionalLight.position.set(...directional.position!!)
    // directional light shadow
    directionalLight.shadow.mapSize.setScalar(shadow.mapSize)
    directionalLight.shadow.camera.near = shadowNear
    directionalLight.shadow.camera.far = shadowFar

    // ambient
    const ambientLight = new AmbientLight(ambient.color, ambient.intensity);

    return [directionalLight, ambientLight, dirLightHelper]
}


