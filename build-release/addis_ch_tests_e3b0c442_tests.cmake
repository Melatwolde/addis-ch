add_test([=[GraphTest.FinalizeProducesContiguousForwardAndReverseCsr]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=GraphTest.FinalizeProducesContiguousForwardAndReverseCsr]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[GraphTest.FinalizeProducesContiguousForwardAndReverseCsr]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_graph.cpp:10]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[GraphTest.UndirectedConstructionStagesBothDirections]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=GraphTest.UndirectedConstructionStagesBothDirections]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[GraphTest.UndirectedConstructionStagesBothDirections]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_graph.cpp:32]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[DijkstraTest.FindsKnownShortestPathAndReconstructsIt]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=DijkstraTest.FindsKnownShortestPathAndReconstructsIt]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[DijkstraTest.FindsKnownShortestPathAndReconstructsIt]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_dijkstra.cpp:33]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[DijkstraTest.ReportsUnreachableTarget]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=DijkstraTest.ReportsUnreachableTarget]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[DijkstraTest.ReportsUnreachableTarget]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_dijkstra.cpp:57]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[DijkstraTest.BidirectionalMatchesOneToAllOnRandomDirectedGraphs]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=DijkstraTest.BidirectionalMatchesOneToAllOnRandomDirectedGraphs]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[DijkstraTest.BidirectionalMatchesOneToAllOnRandomDirectedGraphs]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_dijkstra.cpp:70]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[AStarTest.FindsTheSameShortestDistanceAndPathCostAsDijkstra]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=AStarTest.FindsTheSameShortestDistanceAndPathCostAsDijkstra]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[AStarTest.FindsTheSameShortestDistanceAndPathCostAsDijkstra]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_astar.cpp:11]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[AStarTest.MatchesDijkstraOnRandomDirectedGeographicGraphs]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=AStarTest.MatchesDijkstraOnRandomDirectedGeographicGraphs]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[AStarTest.MatchesDijkstraOnRandomDirectedGeographicGraphs]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_astar.cpp:29]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ContractionHierarchiesTest.MatchesDijkstraOnKnownDirectedGraph]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=ContractionHierarchiesTest.MatchesDijkstraOnKnownDirectedGraph]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ContractionHierarchiesTest.MatchesDijkstraOnKnownDirectedGraph]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_ch_correctness.cpp:70]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ContractionHierarchiesTest.HonorsAnExplicitContractionOrder]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=ContractionHierarchiesTest.HonorsAnExplicitContractionOrder]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ContractionHierarchiesTest.HonorsAnExplicitContractionOrder]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_ch_correctness.cpp:89]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ContractionHierarchiesTest.HandlesDirectedPathologicalCases]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=ContractionHierarchiesTest.HandlesDirectedPathologicalCases]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ContractionHierarchiesTest.HandlesDirectedPathologicalCases]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_ch_correctness.cpp:104]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ContractionHierarchiesTest.BrutalRandomAllPairsMatchDijkstraExactly]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=ContractionHierarchiesTest.BrutalRandomAllPairsMatchDijkstraExactly]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ContractionHierarchiesTest.BrutalRandomAllPairsMatchDijkstraExactly]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_ch_correctness.cpp:128]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ContractionHierarchiesTest.RoadNetworkAudit]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=ContractionHierarchiesTest.RoadNetworkAudit]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ContractionHierarchiesTest.RoadNetworkAudit]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_ch_correctness.cpp:157]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[QueryServerTest.ConcurrentRequestsMatchExpectedRoutes]=]  /home/zoe/addis-ch/build-release/addis_ch_tests [==[--gtest_filter=QueryServerTest.ConcurrentRequestsMatchExpectedRoutes]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[QueryServerTest.ConcurrentRequestsMatchExpectedRoutes]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[/home/zoe/addis-ch/tests/test_query_server.cpp:12]==]
    WORKING_DIRECTORY [==[/home/zoe/addis-ch/build-release]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(addis_ch_tests_TESTS [==[GraphTest.FinalizeProducesContiguousForwardAndReverseCsr]==] [==[GraphTest.UndirectedConstructionStagesBothDirections]==] [==[DijkstraTest.FindsKnownShortestPathAndReconstructsIt]==] [==[DijkstraTest.ReportsUnreachableTarget]==] [==[DijkstraTest.BidirectionalMatchesOneToAllOnRandomDirectedGraphs]==] [==[AStarTest.FindsTheSameShortestDistanceAndPathCostAsDijkstra]==] [==[AStarTest.MatchesDijkstraOnRandomDirectedGeographicGraphs]==] [==[ContractionHierarchiesTest.MatchesDijkstraOnKnownDirectedGraph]==] [==[ContractionHierarchiesTest.HonorsAnExplicitContractionOrder]==] [==[ContractionHierarchiesTest.HandlesDirectedPathologicalCases]==] [==[ContractionHierarchiesTest.BrutalRandomAllPairsMatchDijkstraExactly]==] [==[ContractionHierarchiesTest.RoadNetworkAudit]==] [==[QueryServerTest.ConcurrentRequestsMatchExpectedRoutes]==])
