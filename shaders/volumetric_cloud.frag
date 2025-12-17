#version 330 core
in vec2 TexCoord;
in vec3 RayDir;

out vec4 FragColor;

uniform vec3 cameraPos;
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform float time;
uniform vec2 resolution;

// --------------------- Quality Settings ---------------------
const int   MAX_STEPS = 64;        // Optimized for performance
const float STEP_SIZE = 1.0;
const float SHADOW_STEPS = 4.0;    // Steps towards sun for shadows
const float CLOUD_BASE = 12.0;
const float CLOUD_HEIGHT = 50.0;     // Thicker clouds
const float DENSITY_FACTOR = 0.04; // Global density multiplier

// Colors
const vec3 SKY_TOP = vec3(0.05, 0.25, 0.70); // Deep rich blue
const vec3 SKY_HORIZON = vec3(0.40, 0.60, 0.85); // Hazy lighter blue
const vec3 SUN_COLOR = vec3(1.0, 0.9, 0.7);
const vec3 CLOUD_AMBIENT = vec3(0.25, 0.30, 0.40); // Blue-ish grey shadow

// --------------------- Noise ---------------------
float hash(vec3 p) {
    p = fract(p * vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float valueNoise(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash(i + vec3(0.0,0.0,0.0));
    float n100 = hash(i + vec3(1.0,0.0,0.0));
    float n010 = hash(i + vec3(0.0,1.0,0.0));
    float n110 = hash(i + vec3(1.0,1.0,0.0));
    float n001 = hash(i + vec3(0.0,0.0,1.0));
    float n101 = hash(i + vec3(1.0,0.0,1.0));
    float n011 = hash(i + vec3(0.0,1.0,1.0));
    float n111 = hash(i + vec3(1.0,1.0,1.0));
    float nx00 = mix(n000, n100, f.x);
    float nx10 = mix(n010, n110, f.x);
    float nx01 = mix(n001, n101, f.x);
    float nx11 = mix(n011, n111, f.x);
    float nxy0 = mix(nx00, nx10, f.y);
    float nxy1 = mix(nx01, nx11, f.y);
    return mix(nxy0, nxy1, f.z);
}

// 5 Octaves FBM for shape
float fbm(vec3 p) {
    float v = 0.0;
    float amp = 0.5;
    float freq = 1.0;
    for (int i = 0; i < 5; ++i) {
        v += amp * valueNoise(p * freq);
        freq *= 2.02;
        amp *= 0.5;
    }
    return v;
}

// 3 Octaves "Worley-like" FBM for erosion details
float fbmDetail(vec3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 3; ++i) {
        // Invert noise for "wispy" look
        v += amp * (1.0 - abs(valueNoise(p) * 2.0 - 1.0)); 
        p *= 2.5;
        amp *= 0.5;
    }
    return v;
}

// --------------------- Map / Density ---------------------
float getCloudDensity(vec3 pos) {
    // 1. Bounds check (soft)
    float h = (pos.y - CLOUD_BASE) / CLOUD_HEIGHT;
    // Padding to avoid clipping artifacts
    if(h < -0.1 || h > 1.1) return 0.0; 
    
    // 2. Base Shape (Low Frequency)
    vec3 p = pos * 0.015; // Global Scale
    p.x += time * 0.2;   // Wind (Faster)
    float baseInfo = fbm(p);
    
    // 3. Round edges using height mask
    float heightCurve = smoothstep(0.0, 0.3, h) * smoothstep(1.0, 0.6, h); 
    baseInfo *= heightCurve;
    
    // 4. Erode with Detail Noise (High Frequency)
    // Reduce density at edges to make them fluffy
    if(baseInfo > 0.0) {
        vec3 pDet = pos * 0.12; // Higher freq
        pDet.x += time * 0.4;
        float detail = fbmDetail(pDet);
        
        // Erode: subtract detail from base
        float erosion = 0.25 * pow(detail, 3.0);
        baseInfo = max(0.0, baseInfo - erosion);
    }
    
    // 5. Threshold
    // Remap [0.45, 1.0] -> [0.0, 1.0] (Higher start = More empty sky)
    float d = smoothstep(0.45, 0.9, baseInfo);
    
    return d * 0.06; // Slightly denser clouds to compensate for erosion
}

// --------------------- Lighting ---------------------

// Henyey-Greenstein
float hg(float cosTheta, float g) {
    float g2 = g*g;
    return (1.0 - g2) / (4.0 * 3.14159 * pow(1.0 + g2 - 2.0 * g * cosTheta, 1.5));
}

// Dual HG: forward (silver lining) + backward (diffuse)
float phaseFunction(float cosTheta) {
    float forward = hg(cosTheta, 0.6);
    float backward = hg(cosTheta, -0.3); 
    return mix(forward, backward, 0.5); // 50/50 blend
}

// Beer's Law (Attenuation)
float beer(float d) {
    return exp(-d);
}

// Powder Effect (Dark edges facing sun vs bright edges)
// Approshimates in-scattering probablity
float powder(float d) {
    return 1.0 - exp(-d * 2.0);
}

float getLightEnergy(vec3 p, float dIdx, vec3 lDir, float cosTheta) {
    // Raymarch towards sun
    float distToSun = 0.0;
    vec3 lPos = p;
    float totalDens = 0.0;
    
    for(int i=0; i<3; i++) {
        lPos += lDir * (2.0 + float(i)); // Increasing step size
        float d = getCloudDensity(lPos);
        totalDens += d;
    }
    
    float totalExtinction = totalDens * 100.0; // Scaled for visual punch
    
    float transmittance = beer(totalExtinction);
    float powderVal = powder(totalDens * 10.0); // Make thin parts brighter
    
    // Combine
    // "Powder" interaction: Make edges bright, heavy parts dark
    float energy = transmittance * (powderVal + 0.3); // +0.3 ambient base
    
    return energy;
}

// --------------------- Main March ---------------------
vec4 raymarch(vec3 ro, vec3 rd, vec3 skyCol) {
    vec3 accumCol = vec3(0.0);
    float transmittance = 1.0;
    float t = 0.0;
    
    // Bounding Box Intersect
    // Optimization: fast forward to box
    float tBoxStart = 0.0;
    float tBoxEnd = 1000.0;
    
    // Simple plane intersection for start
    if (ro.y < CLOUD_BASE) {
         if (rd.y > 0.0) tBoxStart = (CLOUD_BASE - ro.y) / rd.y;
         else return vec4(skyCol, 1.0);
    } else if (ro.y > CLOUD_BASE + CLOUD_HEIGHT) {
        if (rd.y < 0.0) tBoxStart = (CLOUD_BASE + CLOUD_HEIGHT - ro.y) / rd.y;
        else return vec4(skyCol, 1.0);
    }
    
    t = tBoxStart;
    
    // Main loop
    vec3 lDir = normalize(lightDir);
    float cosTheta = dot(rd, lDir);
    float phase = phaseFunction(cosTheta);
    
    // Add Sun Glare to Sky
    float sunDisk = smoothstep(0.995, 0.999, cosTheta);
    vec3 finalSky = skyCol + SUN_COLOR * sunDisk * 5.0; // Add sun
    
    for(int i=0; i<MAX_STEPS; i++) {
        vec3 p = ro + rd * t;
        
        // Break conditions
        if (transmittance < 0.01) break;
        if (p.y > CLOUD_BASE + CLOUD_HEIGHT + 20.0 || p.y < CLOUD_BASE - 20.0) break;
        // Also break if too far? 
        if (t > 500.0) break;
        
        float dens = getCloudDensity(p);
        
        if (dens > 0.0) {
            float dt = STEP_SIZE;
            
            // Lighting
            float lightE = getLightEnergy(p, dens, lDir, cosTheta);
            
            vec3 scatter = lightColor * lightE * phase;
            scatter += CLOUD_AMBIENT * 0.1; // Ambient uplift
            
            float sigma_t = dens * 100.0; // Extinction scalar
            float stepTrans = exp(-sigma_t * dt);
            
            // Integrate
            vec3 S = scatter * (1.0 - stepTrans); // Scatter integrated over step
            accumCol += transmittance * S;
            transmittance *= stepTrans;
        }
        
        t += STEP_SIZE;
    }
    
    return vec4(accumCol + finalSky * transmittance, 1.0);
}

void main() {
    vec3 rd = normalize(RayDir);
    
    // Dynamic Sky Gradient
    vec3 sky = mix(SKY_HORIZON, SKY_TOP, max(0.0, rd.y));
    
    vec4 scene = raymarch(cameraPos, rd, sky);
    
    // ACES Tone Mapping (Approximation)
    vec3 color = scene.rgb;
    color = (color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14);
    color = clamp(color, 0.0, 1.0);
    
    // Gamma
    color = pow(color, vec3(1.0/2.2));
    
    FragColor = vec4(color, 1.0);
}