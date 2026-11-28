#include "cvhub/app/sample_graph.hpp"

namespace cvhub::app {

PipelineGraph createOpenCVSampleGraph() {
    PipelineGraph graph;
    graph.nodes = {
        GraphNode{
            .instanceId = "source",
            .nodeId = "common.test_image",
            .parameters = {{"width", 640}, {"height", 360}},
        },
        GraphNode{
            .instanceId = "resize",
            .nodeId = "opencv.resize",
            .parameters =
                {{"dsize", 0}, {"fx", 0.5}, {"fy", 0.5}, {"interpolation", 1}}, // INTER_LINEAR
        },
        GraphNode{
            .instanceId = "gray",
            .nodeId = "opencv.cvt_color",
            .parameters = {{"code", 6}, {"dstCn", 0}}, // COLOR_BGR2GRAY
        },
        GraphNode{
            .instanceId = "blur",
            .nodeId = "opencv.gaussian_blur",
            .parameters = {{"ksize", 9}, {"sigmaX", 0.0}, {"sigmaY", 0.0}, {"borderType", 0}},
        },
    };

    graph.edges = {
        {.fromNode = "source", .fromPort = "image", .toNode = "resize", .toPort = "image"},
        {.fromNode = "resize", .fromPort = "image", .toNode = "gray", .toPort = "image"},
        {.fromNode = "gray", .fromPort = "image", .toNode = "blur", .toPort = "image"},
    };

    return graph;
}

} // namespace cvhub::app
