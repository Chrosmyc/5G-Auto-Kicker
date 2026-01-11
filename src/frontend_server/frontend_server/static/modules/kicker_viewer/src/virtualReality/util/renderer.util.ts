import { PCFSoftShadowMap, SRGBColorSpace, WebGLRenderer } from "three";

export function setupRenderer(){
    const renderer = new WebGLRenderer({ antialias: true })
    renderer.outputColorSpace = SRGBColorSpace;
    renderer.shadowMap.enabled = true;
    renderer.shadowMap.type = PCFSoftShadowMap;
    return renderer
}