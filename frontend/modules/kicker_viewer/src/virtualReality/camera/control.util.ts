import { PerspectiveCamera } from "three";
import { OrbitControls } from "three/examples/jsm/Addons.js";
import { degToRad } from "three/src/math/MathUtils.js";
import { CAMERA_DEFAULT_SETTINGS, ControlSettings } from "./camera.config";
import { supplement } from "../../global/utility/util";


export function setupControls(camera: PerspectiveCamera, canvas: HTMLCanvasElement, settings?: Partial<ControlSettings>) {
  const { distance, rotateSpeed } = supplement(settings, CAMERA_DEFAULT_SETTINGS.controls)
  const controls = new OrbitControls(camera, canvas)
  controls.minDistance = distance;
  controls.rotateSpeed = rotateSpeed
  controls.maxPolarAngle = degToRad(75)
  controls.enablePan = true
  controls.update();
  return controls
}